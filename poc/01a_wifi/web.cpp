// ESP32-DMX-Deck — web server (Stage 1a)
// SPDX-License-Identifier: GPL-3.0-or-later
#include "web.h"
#include "net.h"
#include "web_styles.h"
#include "web_pages.h"
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

namespace web {

static AsyncWebServer server(80);

static void sendProgmem(AsyncWebServerRequest *req, const char *type, const char *data, bool cache) {
  AsyncWebServerResponse *r = req->beginResponse(200, type, (const uint8_t *)data, strlen_P(data));
  r->addHeader("Cache-Control", cache ? "max-age=86400" : "no-store");
  req->send(r);
}

static String formArg(AsyncWebServerRequest *req, const char *name) {
  return req->hasParam(name, true) ? req->getParam(name, true)->value() : String();
}

static String statusJson() {
  String j = "{";
  j += "\"fw\":\"" FW_VERSION "\",";
  j += "\"mode\":\"" + String(net::modeName()) + "\",";
  j += "\"ssid\":\"" + net::jsonEscape(net::savedSsid()) + "\",";
  j += "\"hotspot\":\"" + net::hotspotSsid() + "\",";
  j += "\"host\":\"" + net::hostname() + "\",";
  j += "\"ip\":\"" + net::ip().toString() + "\",";
  j += "\"linked\":" + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",";
  j += "\"rssi\":" + String(net::rssi()) + ",";
  j += "\"closesIn\":" + String(net::hotspotClosesIn()) + ",";
  j += "\"uptime\":" + String(millis() / 1000) + ",";
  j += "\"heap\":" + String(ESP.getFreeHeap());
  j += "}";
  return j;
}

void begin() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) { sendProgmem(r, "text/html", HOME_PAGE, false); });
  server.on("/network", HTTP_GET, [](AsyncWebServerRequest *r) { sendProgmem(r, "text/html", NETWORK_PAGE, false); });
  server.on("/touch.css", HTTP_GET, [](AsyncWebServerRequest *r) { sendProgmem(r, "text/css", TOUCH_CSS, true); });

  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *r) {
    r->send(200, "application/json", statusJson());
  });
  server.on("/api/scan", HTTP_GET, [](AsyncWebServerRequest *r) {
    r->send(200, "application/json", net::scanJson());
  });

  server.on("/api/wifi", HTTP_POST, [](AsyncWebServerRequest *r) {
    String ssid = formArg(r, "ssid"); ssid.trim();
    String pass = formArg(r, "pass");
    if (ssid.isEmpty() || ssid.length() > 32) { r->send(400, "text/plain", "Network name must be 1-32 characters."); return; }
    if (pass.length() && (pass.length() < 8 || pass.length() > 63)) {
      r->send(400, "text/plain", "Wi-Fi passwords are 8-63 characters (or blank for an open network)."); return;
    }
    net::requestConnect(ssid, pass);
    r->send(200, "text/plain", "ok");
  });
  server.on("/api/hostname", HTTP_POST, [](AsyncWebServerRequest *r) {
    if (net::setHostname(formArg(r, "name"))) r->send(200, "text/plain", "ok");
    else r->send(400, "text/plain", "Use 1-32 letters, numbers or dashes (not at the start or end).");
  });
  server.on("/api/forget", HTTP_POST, [](AsyncWebServerRequest *r) {
    net::requestForget();
    r->send(200, "text/plain", "ok");
  });

  // Captive portal: in hotspot mode, anything else (phone "is there internet?"
  // checks, typed URLs) gets redirected to the home page.
  server.onNotFound([](AsyncWebServerRequest *r) {
    if (net::mode() == net::Mode::Hotspot) {
      r->redirect("http://" + net::ip().toString() + "/");
    } else {
      r->send(404, "text/plain", "Not found");
    }
  });

  server.begin();
  Serial.printf("[%7.1fs] web: server started on port 80\r\n", millis() / 1000.0);
}

}  // namespace web
