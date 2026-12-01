// ESP32-DMX-Deck — Wi-Fi manager (station + fallback hotspot)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Behaviour:
//  - Saved network? Join it. Not joined within 30 s -> start a hotspot
//    (AP+STA) so a phone can reach the setup page.
//  - Lost the network for 30 s while connected -> hotspot again.
//  - In hotspot mode the saved network is retried every 60 s, but only while
//    nobody is connected to the hotspot (retrying can move the radio channel
//    and drop hotspot clients).
//  - Once the saved network is joined, the hotspot shuts down right away if
//    it's empty, or after HOTSPOT_CLOSE_MS if a phone is still on it (phones
//    often stay on a no-internet network until it disappears).
//  - A DNS server answers every name with the hotspot IP, so phones show the
//    setup page automatically (captive portal).

#include "net.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include "captive_dns.h"
#include <Preferences.h>
#include <esp_mac.h>
#include <esp_wifi.h>

namespace net {

static constexpr uint32_t CONNECT_TIMEOUT_MS  = 30000;
static constexpr uint32_t LOST_TIMEOUT_MS     = 30000;
static constexpr uint32_t HOTSPOT_RETRY_MS    = 60000;
static constexpr uint32_t HOTSPOT_CLOSE_MS    = 60000;
static const IPAddress    HOTSPOT_IP(192, 168, 4, 1);

static Preferences prefs;
static Mode        s_mode = Mode::Connecting;
static String      s_ssid, s_pass, s_host;
static uint32_t    s_stateSince = 0;     // when the current mode started
static uint32_t    s_lostSince  = 0;     // when a connected link dropped (0 = not lost)
static uint32_t    s_lastRetry  = 0;
static bool        s_hotspotUp  = false;
static bool        s_mdnsUp     = false;
static uint32_t    s_closeAt    = 0;     // hotspot close deadline after joining (0 = none)

// pending requests from the web task
static volatile bool s_pendingConnect = false, s_pendingForget = false, s_pendingHost = false;
static String        s_newSsid, s_newPass, s_newHost;

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%7.1fs] wifi: %s\r\n", millis() / 1000.0, buf);
}

static void startMdns() {
  if (s_mdnsUp) MDNS.end();
  s_mdnsUp = MDNS.begin(s_host.c_str());
  if (s_mdnsUp) {
    MDNS.addService("http", "tcp", 80);
    logf("mDNS: http://%s.local", s_host.c_str());
  } else {
    logf("mDNS failed to start");
  }
}

static void startHotspot() {
  if (s_hotspotUp) return;
  WiFi.mode(s_ssid.length() ? WIFI_AP_STA : WIFI_AP);
  // Hand out our own IP as the DNS server. Without the last argument the
  // core offers no DNS at all, so phones can't look up their "is there
  // internet?" check address and never show the sign-in pop-up.
  WiFi.softAPConfig(HOTSPOT_IP, HOTSPOT_IP, IPAddress(255, 255, 255, 0),
                    IPAddress((uint32_t)0), HOTSPOT_IP);
  const String apName = hotspotSsid();
  // Open network (easy first-time setup). With no saved network we pin it to
  // channel 1; in AP+STA mode the channel follows the saved network's.
  if (!WiFi.softAP(apName.c_str(), nullptr, 1)) {
    logf("ERROR: hotspot \"%s\" failed to start", apName.c_str());
  }
  // Most compatible radio settings for older laptop adapters: 20 MHz, b/g/n.
  esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW20);
  esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
  // Note: we deliberately do NOT announce a captive-portal URL in DHCP
  // (RFC 8910, WiFi.AP.enableDhcpCaptivePortal()). On Android 17 that made
  // the phone probe http://192.168.4.1/ instead of its usual generate_204
  // check, and it then reported "no internet" with no sign-in prompt.
  captive_dns::start(HOTSPOT_IP);
  s_hotspotUp = true;
  s_mode = Mode::Hotspot;
  s_stateSince = s_lastRetry = millis();
  startMdns();
  logf("hotspot up: \"%s\" (open, channel %d) at http://%s/",
       apName.c_str(), WiFi.channel(), HOTSPOT_IP.toString().c_str());
}

static void stopHotspot() {
  s_closeAt = 0;
  if (!s_hotspotUp) return;
  captive_dns::stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  s_hotspotUp = false;
  logf("hotspot down");
}

static void startStation() {
  WiFi.setHostname(s_host.c_str());
  if (!s_hotspotUp) WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
  // Scan every channel and join the strongest access point with this name
  // (the default joins the first one found, which may be a distant one).
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  WiFi.begin(s_ssid.c_str(), s_pass.c_str());
  logf("joining \"%s\"", s_ssid.c_str());
}

void begin() {
  prefs.begin("net", false);
  s_ssid = prefs.getString("ssid", "");
  s_pass = prefs.getString("pass", "");
  s_host = prefs.getString("host", DEFAULT_HOSTNAME);

  WiFi.persistent(false);          // we keep credentials in our own prefs
  WiFi.setAutoReconnect(true);
  WiFi.setHostname(s_host.c_str());

  if (s_ssid.isEmpty()) {
    logf("no saved network");
    startHotspot();
  } else {
    s_mode = Mode::Connecting;
    s_stateSince = millis();
    startStation();
  }
}

static void applyPending() {
  if (s_pendingHost) {
    s_pendingHost = false;
    s_host = s_newHost;
    prefs.putString("host", s_host);
    WiFi.setHostname(s_host.c_str());
    startMdns();
  }
  if (s_pendingForget) {
    s_pendingForget = false;
    prefs.remove("ssid"); prefs.remove("pass");
    s_ssid = ""; s_pass = "";
    WiFi.disconnect(false, true);
    logf("saved network forgotten");
    startHotspot();
  }
  if (s_pendingConnect) {
    s_pendingConnect = false;
    if (s_newPass.isEmpty() && s_newSsid == s_ssid) s_newPass = s_pass;  // keep saved password
    s_ssid = s_newSsid; s_pass = s_newPass;
    prefs.putString("ssid", s_ssid);
    prefs.putString("pass", s_pass);
    if (s_hotspotUp) WiFi.mode(WIFI_AP_STA);
    startStation();
    s_lastRetry = millis();
    if (!s_hotspotUp) { s_mode = Mode::Connecting; s_stateSince = millis(); }
  }
}

void loop() {
  applyPending();
  const uint32_t now = millis();
  const bool linked = WiFi.status() == WL_CONNECTED;


  switch (s_mode) {
    case Mode::Connecting:
      if (linked) {
        s_mode = Mode::Connected; s_stateSince = now; s_lostSince = 0;
        logf("connected to \"%s\", IP %s, signal %d dBm",
             s_ssid.c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
        startMdns();
      } else if (now - s_stateSince > CONNECT_TIMEOUT_MS) {
        logf("could not join \"%s\" within %lus", s_ssid.c_str(), CONNECT_TIMEOUT_MS / 1000);
        startHotspot();
      }
      break;

    case Mode::Connected:
      if (linked) {
        if (s_lostSince) { logf("link back"); s_lostSince = 0; }
      } else {
        if (!s_lostSince) { s_lostSince = now; logf("link lost, waiting for auto-reconnect"); }
        else if (now - s_lostSince > LOST_TIMEOUT_MS) { s_lostSince = 0; startHotspot(); }
      }
      break;

    case Mode::Hotspot:
      if (s_ssid.length() && linked) {
        const bool empty = WiFi.softAPgetStationNum() == 0;
        if (!empty && !s_closeAt) {
          s_closeAt = now + HOTSPOT_CLOSE_MS;
          logf("joined \"%s\" (IP %s); hotspot closes in %lus",
               s_ssid.c_str(), WiFi.localIP().toString().c_str(), HOTSPOT_CLOSE_MS / 1000);
        }
        if (empty || (s_closeAt && (int32_t)(now - s_closeAt) >= 0)) {
          stopHotspot();
          s_mode = Mode::Connected; s_stateSince = now;
          logf("connected to \"%s\", IP %s", s_ssid.c_str(), WiFi.localIP().toString().c_str());
          startMdns();
        }
      } else if (s_closeAt) {
        s_closeAt = 0;   // lost the network again before closing; keep the hotspot
        logf("lost \"%s\" before hotspot closed; keeping hotspot", s_ssid.c_str());
      } else if (s_ssid.length() && WiFi.softAPgetStationNum() == 0 &&
                 now - s_lastRetry > HOTSPOT_RETRY_MS) {
        s_lastRetry = now;
        logf("retrying \"%s\" (hotspot empty)", s_ssid.c_str());
        startStation();
      }
      break;
  }
}

Mode mode() { return s_mode; }
const char *modeName() {
  switch (s_mode) {
    case Mode::Connecting: return "connecting";
    case Mode::Connected:  return "connected";
    default:               return "hotspot";
  }
}
String hostname()  { return s_host; }
String savedSsid() { return s_ssid; }
String hotspotSsid() {
  // Factory MAC from the chip's eFuse: always valid, regardless of radio mode.
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char buf[24]; snprintf(buf, sizeof(buf), APP_HOTSPOT_PREFIX "%02X%02X", mac[4], mac[5]);
  return buf;
}
IPAddress ip() { return WiFi.status() == WL_CONNECTED ? WiFi.localIP() : HOTSPOT_IP; }
int rssi() { return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0; }
int hotspotClosesIn() {
  if (!s_closeAt) return -1;
  int32_t ms = (int32_t)(s_closeAt - millis());
  return ms > 0 ? (ms + 999) / 1000 : 0;
}

void requestConnect(const String &ssid, const String &pass) {
  s_newSsid = ssid; s_newPass = pass; s_pendingConnect = true;
}
void requestForget() { s_pendingForget = true; }

bool setHostname(const String &name) {
  if (name.length() < 1 || name.length() > 32) return false;
  for (char c : name) {
    if (!(isalnum((unsigned char)c) || c == '-')) return false;
  }
  if (name[0] == '-' || name[name.length() - 1] == '-') return false;
  s_newHost = name; s_newHost.toLowerCase(); s_pendingHost = true;
  return true;
}

String jsonEscape(const String &s) {
  String o; o.reserve(s.length() + 8);
  for (char c : s) {
    switch (c) {
      case '"':  o += "\\\""; break;
      case '\\': o += "\\\\"; break;
      case '\n': o += "\\n";  break;
      case '\r': o += "\\r";  break;
      case '\t': o += "\\t";  break;
      default:
        if ((uint8_t)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
        else o += c;
    }
  }
  return o;
}

String scanJson() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) {             // not started yet
    WiFi.scanNetworks(true);
    return "{\"scanning\":true}";
  }
  if (n == WIFI_SCAN_RUNNING) return "{\"scanning\":true}";

  // de-duplicate by SSID, keep strongest
  String out = "{\"networks\":[";
  bool first = true;
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool dup = false;
    int aps = 0;
    for (int j = 0; j < n; j++) if (WiFi.SSID(j) == ssid) aps++;
    for (int j = 0; j < n; j++) {
      if (j != i && WiFi.SSID(j) == ssid &&
          (WiFi.RSSI(j) > WiFi.RSSI(i) || (WiFi.RSSI(j) == WiFi.RSSI(i) && j < i))) { dup = true; break; }
    }
    if (dup) continue;
    if (!first) out += ',';
    first = false;
    out += "{\"ssid\":\"" + jsonEscape(ssid) + "\",\"rssi\":" + String(WiFi.RSSI(i)) +
           ",\"ch\":" + String(WiFi.channel(i)) + ",\"aps\":" + String(aps) +
           ",\"open\":" + (WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false") + "}";
  }
  out += "]}";
  WiFi.scanDelete();
  return out;
}

}  // namespace net
