// ESP32-DMX-Deck — scenes and DMX channel settings
// SPDX-License-Identifier: GPL-3.0-or-later
#include "scenes.h"
#include "dmx.h"
#include "net.h"            // jsonEscape
#include <Preferences.h>
#include <mutex>

namespace scenes {

static Preferences prefs;
static std::mutex  mtx;
static Scene       s_scene[COUNT];
static int         s_active = 0;
static volatile uint32_t s_version = 1;
static int         s_first = 1;
static String      s_chName[CHANNELS];
static uint16_t    s_defaultFade = 30;      // 3.0 s

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%7.1fs] scenes: %s\r\n", millis() / 1000.0, buf);
}

static void defaults(int n, Scene &s) {
  memset(&s, 0, sizeof(s));
  if (n == 1) strcpy(s.name, "Off");
  else snprintf(s.name, sizeof(s.name), "Scene %d", n);
  s.fadeDs = FADE_DEFAULT;
  s.operatorEdit = n >= 3;          // 1 (Off) and 2 admin-only by default
}

void begin() {
  prefs.begin("scenes", false);
  for (int n = 1; n <= COUNT; n++) {
    Scene &s = s_scene[n - 1];
    char key[4]; snprintf(key, sizeof(key), "s%d", n);
    if (prefs.getBytes(key, &s, sizeof(s)) != sizeof(s)) defaults(n, s);
    s.name[SCENE_NAME_MAX] = 0;
  }
  defaults(1, s_scene[0]);          // Off is fixed
  s_first = prefs.getInt("first", 1);
  s_defaultFade = prefs.getUShort("fade", 30);
  String names = prefs.getString("chnames", "");
  int from = 0;
  for (int i = 0; i < CHANNELS; i++) {
    int nl = names.indexOf('\n', from);
    s_chName[i] = names.substring(from, nl < 0 ? names.length() : nl);
    from = nl < 0 ? names.length() : nl + 1;
  }
  logf("8 scenes on DMX channels %d-%d", s_first, s_first + CHANNELS - 1);
}

const Scene &get(int n) { return s_scene[constrain(n, 1, COUNT) - 1]; }

bool canEdit(int n, auth::Role role) {
  if (n < 2 || n > COUNT) return false;               // Off can't be edited
  if (role == auth::Role::Admin) return true;
  return role == auth::Role::Operator && s_scene[n - 1].operatorEdit;
}

String save(int n, const String &name, const uint8_t *levels, uint16_t fadeDs,
            int operatorEdit, auth::Role role) {
  if (n == 1) return "Scene 1 (Off) can't be changed.";
  if (n < 2 || n > COUNT) return "No such scene.";
  if (!canEdit(n, role)) return "Only the admin can edit this scene.";
  String nm = name; nm.trim();
  if (nm.isEmpty()) return "Give the scene a name.";
  if (nm.length() > SCENE_NAME_MAX) return "Scene names can be up to " + String(SCENE_NAME_MAX) + " characters.";
  if (fadeDs != FADE_DEFAULT && fadeDs > 600) return "Fade time can be up to 60 s.";
  std::lock_guard<std::mutex> lk(mtx);
  Scene &s = s_scene[n - 1];
  strlcpy(s.name, nm.c_str(), sizeof(s.name));
  memcpy(s.level, levels, CHANNELS);
  s.fadeDs = fadeDs;
  if (operatorEdit >= 0 && role == auth::Role::Admin) s.operatorEdit = operatorEdit ? 1 : 0;
  char key[4]; snprintf(key, sizeof(key), "s%d", n);
  prefs.putBytes(key, &s, sizeof(s));
  s_version++;
  logf("scene %d \"%s\" saved", n, s.name);
  return String();
}

void recall(int n) {
  if (n < 1 || n > COUNT) return;
  const Scene &s = s_scene[n - 1];
  for (int i = 0; i < CHANNELS; i++) dmx::set(s_first + i, s.level[i]);
  s_active = n;
  logf("recalled scene %d \"%s\"%s", n, s.name, dmx::output() ? "" : " (DMX output is off)");
}

int active() { return s_active; }
void setActive(int n) { if (n >= 1 && n <= COUNT) s_active = n; }
uint32_t version() { return s_version; }

int      firstChannel()       { return s_first; }
String   channelName(int i)   { return (i >= 0 && i < CHANNELS) ? s_chName[i] : String(); }
uint16_t defaultFadeDs()      { return s_defaultFade; }

String saveSettings(int first, const String names[CHANNELS], uint16_t defaultFadeDs) {
  if (first < 1 || first > dmx::UNIVERSE - CHANNELS + 1) return "First channel must be 1-497.";
  if (defaultFadeDs > 600) return "Default fade can be up to 60 s.";
  String joined;
  for (int i = 0; i < CHANNELS; i++) {
    String nm = names[i]; nm.trim(); nm.replace("\n", " ");
    if (nm.length() > CHNAME_MAX) return "Channel names can be up to " + String(CHNAME_MAX) + " characters.";
    if (i) joined += '\n';
    joined += nm;
  }
  std::lock_guard<std::mutex> lk(mtx);
  s_first = first;
  s_defaultFade = defaultFadeDs;
  int from = 0;
  for (int i = 0; i < CHANNELS; i++) {
    int nl = joined.indexOf('\n', from);
    s_chName[i] = joined.substring(from, nl < 0 ? joined.length() : nl);
    from = nl < 0 ? joined.length() : nl + 1;
  }
  prefs.putInt("first", s_first);
  prefs.putUShort("fade", s_defaultFade);
  prefs.putString("chnames", joined);
  s_version++;
  logf("DMX settings saved: channels %d-%d, default fade %.1f s", s_first, s_first + CHANNELS - 1, s_defaultFade / 10.0);
  return String();
}

static String levelsJson(const uint8_t *lv) {
  String j = "[";
  for (int i = 0; i < CHANNELS; i++) { if (i) j += ','; j += String(lv[i]); }
  return j + "]";
}

String settingsJson() {
  String j = "{\"first\":" + String(s_first) + ",\"fade\":" + String(s_defaultFade / 10.0, 1) + ",\"names\":[";
  for (int i = 0; i < CHANNELS; i++) { if (i) j += ','; j += "\"" + net::jsonEscape(s_chName[i]) + "\""; }
  return j + "]}";
}

String json(auth::Role role) {
  uint8_t stage[CHANNELS];
  for (int i = 0; i < CHANNELS; i++) stage[i] = dmx::get(s_first + i);
  String j = "{\"role\":\"" + String(auth::roleName(role)) + "\"";
  j += ",\"output\":" + String(dmx::output() ? "true" : "false");
  j += ",\"active\":" + String(s_active) + ",\"sv\":" + String(s_version);
  j += ",\"settings\":" + settingsJson();
  j += ",\"stage\":" + levelsJson(stage);
  j += ",\"scenes\":[";
  for (int n = 1; n <= COUNT; n++) {
    const Scene &s = s_scene[n - 1];
    if (n > 1) j += ',';
    j += "{\"n\":" + String(n) + ",\"name\":\"" + net::jsonEscape(s.name) + "\"";
    j += ",\"levels\":" + levelsJson(s.level);
    j += ",\"fade\":" + (s.fadeDs == FADE_DEFAULT ? String("null") : String(s.fadeDs / 10.0, 1));
    j += ",\"op\":" + String(s.operatorEdit ? "true" : "false");
    j += ",\"edit\":" + String(canEdit(n, role) ? "true" : "false") + "}";
  }
  return j + "]}";
}

}  // namespace scenes
