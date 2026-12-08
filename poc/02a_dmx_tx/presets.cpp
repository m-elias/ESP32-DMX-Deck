// ESP32-DMX-Deck — presets and DMX channel settings
// SPDX-License-Identifier: GPL-3.0-or-later
#include "presets.h"
#include "dmx.h"
#include "net.h"            // jsonEscape
#include <Preferences.h>
#include <mutex>

namespace presets {

static Preferences prefs;
static std::mutex  mtx;
static Preset       s_preset[COUNT];
static int         s_active = 0;
static volatile uint32_t s_version = 1;
static int         s_first = 1;
static String      s_chName[CHANNELS];
static uint16_t    s_defaultFade = 30;      // 3.0 s
static uint16_t    s_fastDs = 5, s_slowDs = 80;   // 0.5 s, 8 s
static int         s_masterStep = 10;       // %
static int         s_handback = 0, s_blinks = 2, s_blinkGrey = 40;
static volatile bool s_held = false;
static int         s_lastPreset = 1;           // last preset recalled before the console took over
static int         s_powerOn = 1;             // 0 Off, 1 last preset + master
static int         s_savedPreset = 1, s_savedMaster = 100;   // as stored, to skip needless writes
static volatile uint32_t s_masterChangedAt = 0;
static volatile bool s_manual = false;
// Undo (one level) and "has anything changed on stage since the save"
static Preset   s_undoPrev;
static int      s_undoN = 0;
static uint32_t s_undoAt = 0;                 // when the last save happened
static volatile uint32_t s_stageChanges = 0;  // bumped by recalls, Lights -/+, live faders
static uint32_t s_undoStage = 0;              // ...as it was at the last save
// Before saving preset n: keep its old version. Saving the same preset again
// within 30 s (adjust, save, adjust, save) keeps the version from before the first.
static void keepForUndo(int n) {
  if (!(s_undoN == n && millis() - s_undoAt < 30000)) { s_undoPrev = s_preset[n - 1]; s_undoN = n; }
  s_undoAt = millis();
}

// Before levels went past full: one byte per channel. Converted on first boot.
struct PresetV1 { char name[PRESET_NAME_MAX + 1]; uint8_t level[CHANNELS]; uint16_t fadeDs; uint8_t operatorEdit; };

// ---- fade engine (runs on the DMX task, ~40 steps a second) ----
static portMUX_TYPE fmux = portMUX_INITIALIZER_UNLOCKED;
static float    f_from[CHANNELS], f_to[CHANNELS];   // crossfade start/end (end = preset at 100%)
static uint32_t f_start = 0, f_dur = 0;
static volatile bool f_fading = false;
// Soft start: a channel coming up from dark eases in (slow start, then catches
// up) and takes at least SOFT_MIN_MS, so cold tungsten filaments warm gently.
// Lit channels and fades down keep their exact timing.
constexpr uint32_t SOFT_MIN_MS = 500;
constexpr float    SOFT_FROM = 3.0f;                  // "dark": below about 1 %
static bool     f_soft[CHANNELS];
static uint8_t  s_maxPct[CHANNELS];                  // per-channel maximum output, %
static uint8_t capOut(int i, float v) {             // final output level for channel i
  const float cap = s_maxPct[i] >= 100 ? 255.0f : s_maxPct[i] * 2.55f;
  if (v > cap) v = cap; if (v < 0) v = 0;
  return (uint8_t)lroundf(v);
}
// Where channel i is at time now (fmux held).
static float fadeAt(int i, uint32_t now, bool &busy) {
  const uint32_t el = now - f_start;
  if (f_soft[i]) {
    const uint32_t dur = f_dur > SOFT_MIN_MS ? f_dur : SOFT_MIN_MS;
    float t = (float)el / dur; if (t < 1) busy = true; else t = 1;
    t = t * t * (3 - 2 * t);                           // ease in and out
    return f_from[i] + (f_to[i] - f_from[i]) * t;
  }
  float t = f_dur ? (float)el / f_dur : 1.0f; if (t < 1) busy = true; else t = 1;
  return f_from[i] + (f_to[i] - f_from[i]) * t;
}
static volatile bool f_engaged = false;   // the engine owns the preset channels (after a recall)
static int      s_master = 100;             // target %
static float    m_now = 100, m_from = 100;  // master ramps over 250 ms
static uint32_t m_start = 0;
static bool     m_ramping = false;
static int      s_fadeMode = 1;             // Normal

void recall(int n);
static void logf(const char *fmt, ...);

// Console hand-off (runs on the DMX task).
static void modeHook(dmx::Mode from, dmx::Mode to) {
  if (to == dmx::Mode::Console) {
    if (s_active) s_lastPreset = s_active;
    portENTER_CRITICAL(&fmux); f_fading = false; m_ramping = false; portEXIT_CRITICAL(&fmux);
    return;
  }
  // Back to Presets: start from exactly what the console was sending.
  dmx::copyInputToOutput();
  portENTER_CRITICAL(&fmux);
  for (int i = 0; i < CHANNELS; i++) f_to[i] = dmx::inputLevel(s_first + i);
  f_fading = false; f_engaged = true; s_master = 100; m_now = 100; m_ramping = false;
  portEXIT_CRITICAL(&fmux);
  s_manual = false;
  if (s_handback == 1) recall(1);
  else if (s_handback == 2) recall(s_lastPreset);
  else { s_active = 0; s_held = true; logf("holding the console's last look"); }
}

static void frameHook(uint32_t now) {
  if (!f_engaged) return;
  float lv[CHANNELS], m;
  bool write = false;
  portENTER_CRITICAL(&fmux);
  if (f_fading) {
    bool busy = false;
    for (int i = 0; i < CHANNELS; i++) lv[i] = fadeAt(i, now, busy);
    if (!busy) f_fading = false;
    write = true;
  } else {
    for (int i = 0; i < CHANNELS; i++) lv[i] = f_to[i];
  }
  if (m_ramping) {
    float t = (float)(now - m_start) / 250;
    if (t >= 1) { t = 1; m_ramping = false; }
    m_now = m_from + (s_master - m_from) * t;
    write = true;
  }
  m = m_now;
  portEXIT_CRITICAL(&fmux);
  if (!write) return;
  for (int i = 0; i < CHANNELS; i++) dmx::set(s_first + i, capOut(i, lv[i] * m / 100.0f));
}

static void logf(const char *fmt, ...) {
  char buf[160];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%7.1fs] presets: %s\r\n", millis() / 1000.0, buf);
}

static void defaults(int n, Preset &s) {
  memset(&s, 0, sizeof(s));
  if (n == 1) strcpy(s.name, "Off");
  else snprintf(s.name, sizeof(s.name), "Preset %d", n);
  s.fadeDs = FADE_DEFAULT;
  s.operatorEdit = n >= 3;          // 1 (Off) and 2 admin-only by default
}

void begin() {
  prefs.begin("scenes", false);   // storage name kept from before the rename (keeps saved presets)
  for (int n = 1; n <= COUNT; n++) {
    Preset &s = s_preset[n - 1];
    char key[4]; snprintf(key, sizeof(key), "s%d", n);
    const size_t len = prefs.getBytesLength(key);
    PresetV1 old;
    if (len == sizeof(s) && prefs.getBytes(key, &s, sizeof(s)) == sizeof(s)) {}
    else if (len == sizeof(old) && prefs.getBytes(key, &old, sizeof(old)) == sizeof(old)) {
      memset(&s, 0, sizeof(s));
      memcpy(s.name, old.name, sizeof(s.name));
      for (int i = 0; i < CHANNELS; i++) s.level[i] = old.level[i];
      s.fadeDs = old.fadeDs; s.operatorEdit = old.operatorEdit;
      prefs.putBytes(key, &s, sizeof(s));
      logf("preset %d converted to the new format", n);
    } else defaults(n, s);
    for (uint16_t &l : s.level) l = min(l, LEVEL_MAX);
    s.name[PRESET_NAME_MAX] = 0;
  }
  defaults(1, s_preset[0]);          // Off is fixed
  s_first = prefs.getInt("first", 1);
  s_defaultFade = prefs.getUShort("fade", 30);
  s_fastDs = prefs.getUShort("fast", 5);
  s_slowDs = prefs.getUShort("slow", 80);
  s_masterStep = prefs.getInt("mstep", 10);
  s_handback = prefs.getInt("hback", 0);
  s_blinks = prefs.getInt("blinks", 2);
  s_blinkGrey = prefs.getInt("bgrey", 40);
  s_powerOn = prefs.getInt("pwron", 1);
  s_savedPreset = constrain(prefs.getInt("last", 1), 1, COUNT);
  s_savedMaster = constrain(prefs.getInt("lastm", 100), 0, MASTER_MAX);
  s_active = 1;                              // start-up: everything at 0 = preset 1 (Off)
  dmx::setFrameHook(frameHook);
  dmx::setModeHook(modeHook);
  memset(s_maxPct, 100, sizeof(s_maxPct));
  if (prefs.getBytesLength("chmax") == sizeof(s_maxPct)) prefs.getBytes("chmax", s_maxPct, sizeof(s_maxPct));
  for (uint8_t &m : s_maxPct) m = constrain(m, 10, 100);
  String names = prefs.getString("chnames", "");
  int from = 0;
  for (int i = 0; i < CHANNELS; i++) {
    int nl = names.indexOf('\n', from);
    s_chName[i] = names.substring(from, nl < 0 ? names.length() : nl);
    from = nl < 0 ? names.length() : nl + 1;
  }
  logf("8 presets on DMX channels %d-%d", s_first, s_first + CHANNELS - 1);

  // Power-up: fade back in to where we were (a power blip mid-service then
  // looks deliberate). If the console is sending, it takes over as usual.
  if (s_powerOn == 1 && s_savedPreset > 1) {
    s_lastPreset = s_savedPreset;
    recall(s_savedPreset);
    if (s_savedMaster != 100) {
      portENTER_CRITICAL(&fmux); s_master = s_savedMaster; m_now = s_savedMaster; m_ramping = false; portEXIT_CRITICAL(&fmux);
    }
    logf("power-up: back to preset %d at %d%%", s_savedPreset, s_savedMaster);
  }
}

int powerOnMode() { return s_powerOn; }

// Remember where we are for the next power-up. A preset number is a few
// bytes, and NVS spreads its writes, so a write per recall is harmless.
static void rememberPreset(int n) {
  if (n != s_savedPreset) { s_savedPreset = n; prefs.putInt("last", n); }
  if (s_savedMaster != 100) { s_savedMaster = 100; prefs.putInt("lastm", 100); }   // recall resets master
}

void loop() {
  const uint32_t t = s_masterChangedAt;
  if (t && millis() - t > 2000) {
    s_masterChangedAt = 0;
    if (s_master != s_savedMaster) { s_savedMaster = s_master; prefs.putInt("lastm", s_master); }
  }
}

const Preset &get(int n) { return s_preset[constrain(n, 1, COUNT) - 1]; }

bool canEdit(int n, auth::Role role) {
  if (n < 2 || n > COUNT) return false;               // Off can't be edited
  if (role == auth::Role::Admin) return true;
  return role == auth::Role::Operator && s_preset[n - 1].operatorEdit;
}

String save(int n, const String &name, const uint16_t *levels, uint16_t fadeDs,
            int operatorEdit, auth::Role role) {
  if (n == 1) return "Preset 1 (Off) can't be changed.";
  if (n < 2 || n > COUNT) return "No such preset.";
  if (!canEdit(n, role)) return "Only the admin can edit this preset.";
  String nm = name; nm.trim();
  if (nm.isEmpty()) return "Give the preset a name.";
  if (nm.length() > PRESET_NAME_MAX) return "Preset names can be up to " + String(PRESET_NAME_MAX) + " characters.";
  if (fadeDs != FADE_DEFAULT && fadeDs > 600) return "Fade time can be up to 60 s.";
  std::lock_guard<std::mutex> lk(mtx);
  keepForUndo(n); s_undoStage = s_stageChanges;
  Preset &s = s_preset[n - 1];
  strlcpy(s.name, nm.c_str(), sizeof(s.name));
  for (int i = 0; i < CHANNELS; i++) s.level[i] = min(levels[i], LEVEL_MAX);
  s.fadeDs = fadeDs;
  if (operatorEdit >= 0 && role == auth::Role::Admin) s.operatorEdit = operatorEdit ? 1 : 0;
  char key[4]; snprintf(key, sizeof(key), "s%d", n);
  prefs.putBytes(key, &s, sizeof(s));
  s_version++;
  logf("preset %d \"%s\" saved", n, s.name);
  return String();
}

void recall(int n) {
  if (n < 1 || n > COUNT) return;
  if (dmx::mode() == dmx::Mode::Console) { logf("recall %d ignored: the console is in control", n); return; }
  s_held = false;
  const Preset &s = s_preset[n - 1];
  const uint16_t ds = s_fadeMode == 0 ? s_fastDs : s_fadeMode == 2 ? s_slowDs
                    : (s.fadeDs == FADE_DEFAULT ? s_defaultFade : s.fadeDs);
  portENTER_CRITICAL(&fmux);
  // From whatever is on stage now (master included) to the preset at 100%.
  for (int i = 0; i < CHANNELS; i++) {
    f_from[i] = dmx::get(s_first + i); f_to[i] = s.level[i];
    f_soft[i] = f_from[i] < SOFT_FROM && f_to[i] > f_from[i];
  }
  f_start = millis(); f_dur = ds * 100UL; f_fading = true; f_engaged = true;
  s_master = 100; m_now = 100; m_ramping = false;
  portEXIT_CRITICAL(&fmux);
  s_active = n; s_manual = false; s_stageChanges++;
  s_masterChangedAt = 0;
  rememberPreset(n);
  logf("recall preset %d \"%s\", fade %.1f s (%s)%s", n, s.name, ds / 10.0, fadeModeName(),
       dmx::forcedOff() ? " (output is forced off)" : "");
}

void saveFromStage(int n, const char *where) {
  if (n < 2 || n > COUNT || n != s_active) return;
  if (dmx::mode() == dmx::Mode::Console) return;
  // The engine's levels times brightness, not the capped output: a preset
  // brightened past full keeps its balance.
  uint16_t lv[CHANNELS];
  portENTER_CRITICAL(&fmux);
  for (int i = 0; i < CHANNELS; i++) lv[i] = (uint16_t)min((long)LEVEL_MAX, lroundf(f_to[i] * m_now / 100.0f));
  portEXIT_CRITICAL(&fmux);
  {
    std::lock_guard<std::mutex> lk(mtx);
    keepForUndo(n);
    Preset &s = s_preset[n - 1];
    memcpy(s.level, lv, sizeof(lv));
    char key[4]; snprintf(key, sizeof(key), "s%d", n);
    prefs.putBytes(key, &s, sizeof(s));
  }
  portENTER_CRITICAL(&fmux);
  for (int i = 0; i < CHANNELS; i++) { f_to[i] = lv[i]; f_from[i] = lv[i]; }
  f_fading = false; f_engaged = true; s_master = 100; m_now = 100; m_ramping = false;
  portEXIT_CRITICAL(&fmux);
  s_masterChangedAt = 0; rememberPreset(n); s_manual = false;
  s_undoStage = ++s_stageChanges;
  s_version++;
  logf("preset %d \"%s\" saved from the stage %s", n, s_preset[n - 1].name, where);
}

// Every lit channel already at full output (call with fmux held).
static bool maxedLocked() {
  bool any = false;
  for (int i = 0; i < CHANNELS; i++) {
    if (f_to[i] <= 0) continue;
    any = true;
    if (f_to[i] * s_master / 100.0f < 254.5f) return false;
  }
  (void)any; return true;
}
bool atMax() {
  if (s_master >= MASTER_MAX) return true;
  portENTER_CRITICAL(&fmux); const bool m = f_engaged && maxedLocked(); portEXIT_CRITICAL(&fmux);
  return m;
}
bool manual() { return s_manual; }

void liveSet(int i, uint8_t v) {
  if (i < 0 || i >= CHANNELS || dmx::mode() == dmx::Mode::Console) return;
  const uint32_t now = millis();
  portENTER_CRITICAL(&fmux);
  if (f_fading) {                      // stop a running fade where it is
    bool busy = false; float at[CHANNELS];
    for (int k = 0; k < CHANNELS; k++) at[k] = fadeAt(k, now, busy);
    memcpy(f_to, at, sizeof(at));
    f_fading = false;
  }
  if (!f_engaged) { for (int k = 0; k < CHANNELS; k++) f_to[k] = dmx::get(s_first + k); f_engaged = true; s_master = 100; m_now = 100; }
  m_ramping = false; m_now = s_master;
  if (m_now < 1) {                     // at 0 %: nothing is lit, start again from 100 %
    for (int k = 0; k < CHANNELS; k++) f_to[k] = 0;
    s_master = 100; m_now = 100;
  }
  f_to[i] = v * 100.0f / m_now;
  portEXIT_CRITICAL(&fmux);
  dmx::set(s_first + i, capOut(i, v)); s_stageChanges++;
  s_manual = true; s_held = false;
}

int undoPreset() { return s_undoN; }
String undo(auth::Role role, const char *where) {
  const int n = s_undoN;
  if (!n) return "Nothing to undo.";
  if (!canEdit(n, role)) return "Only the admin can edit this preset.";
  {
    std::lock_guard<std::mutex> lk(mtx);
    s_preset[n - 1] = s_undoPrev;
    char key[4]; snprintf(key, sizeof(key), "s%d", n);
    prefs.putBytes(key, &s_preset[n - 1], sizeof(Preset));
    s_undoN = 0;
  }
  logf("preset %d \"%s\": save undone %s", n, s_preset[n - 1].name, where);
  // On stage now: show the restored version.
  if (n == s_active && dmx::mode() != dmx::Mode::Console) recall(n);
  s_version++;
  return "";
}
bool undoReady(int n) { return s_undoN == n && millis() - s_undoAt < 30000 && s_stageChanges == s_undoStage; }
bool undoByHold(int n) {
  if (!undoReady(n)) return false;
  return undo(auth::Role::Admin, "on the deck").isEmpty();
}

int master() { return s_master; }
int masterStepPct() { return s_masterStep; }
void masterStep(int dir) {
  if (dmx::mode() == dmx::Mode::Console) return;
  portENTER_CRITICAL(&fmux);
  int m = constrain(s_master + (dir > 0 ? s_masterStep : -s_masterStep), 0, MASTER_MAX);
  if (dir > 0 && maxedLocked()) m = s_master;          // everything already at full
  if (m != s_master) {
    s_stageChanges++;
    if (!f_engaged) {      // nothing recalled yet: take the stage as it is now as 100 %
      for (int i = 0; i < CHANNELS; i++) f_to[i] = dmx::get(s_first + i);
      f_engaged = true;
    }
    m_from = m_now; s_master = m; m_start = millis(); m_ramping = true;
  }
  portEXIT_CRITICAL(&fmux);
  s_masterChangedAt = millis() | 1;
  logf("master %d%%", s_master);
}
int fadeMode() { return s_fadeMode; }
const char *fadeModeName() { return s_fadeMode == 0 ? "Fast" : s_fadeMode == 2 ? "Slow" : "Normal"; }
void cycleFadeMode() { s_fadeMode = (s_fadeMode + 1) % 3; logf("fade: %s", fadeModeName()); }
bool fading() { return f_fading; }
int  handbackMode() { return s_handback; }
bool held() { return s_held; }
int  blinks() { return s_blinks; }
int  blinkGrey() { return s_blinkGrey; }

String saveConsoleSettings(int handback, int blinks, int blinkGrey, int powerOn) {
  if (handback < 0 || handback > 2) return "Unknown hand-back choice.";
  if (blinks < 0 || blinks > 3) return "Blinks must be 0-3.";
  if (blinkGrey < 5 || blinkGrey > 100) return "Blink brightness must be 5-100 %.";
  if (powerOn > 1) return "Unknown power-up choice.";
  if (powerOn >= 0 && powerOn != s_powerOn) { s_powerOn = powerOn; prefs.putInt("pwron", powerOn); }
  s_handback = handback; s_blinks = blinks; s_blinkGrey = blinkGrey;
  prefs.putInt("hback", handback); prefs.putInt("blinks", blinks); prefs.putInt("bgrey", blinkGrey);
  s_version++;
  return String();
}

int active() { return s_active; }
void setActive(int n) { if (n >= 1 && n <= COUNT) { s_active = n; s_manual = false; } }
uint32_t version() { return s_version; }

int      firstChannel()       { return s_first; }
String   channelName(int i)   { return (i >= 0 && i < CHANNELS) ? s_chName[i] : String(); }
uint16_t defaultFadeDs()      { return s_defaultFade; }
uint16_t fastDs()             { return s_fastDs; }
uint16_t slowDs()             { return s_slowDs; }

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
  const int oldFirst = s_first;
  s_first = first;
  s_defaultFade = defaultFadeDs;
  if (first != oldFirst) {
    // Presets are stored per position (1-16), not per DMX channel, so they now
    // play on the new channels. Clear the old ones that are no longer ours,
    // and put the current look on the new ones right away.
    for (int ch = oldFirst; ch < oldFirst + CHANNELS; ch++)
      if (ch < first || ch >= first + CHANNELS) dmx::set(ch, 0);
    portENTER_CRITICAL(&fmux);
    if (f_engaged) { m_from = m_now; m_start = millis(); m_ramping = true; }   // makes the next frame write
    portEXIT_CRITICAL(&fmux);
  }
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

String saveFadeSettings(uint16_t fastDs, uint16_t slowDs, int masterStep) {
  if (fastDs > 600 || slowDs > 600) return "Fade times can be up to 60 s.";
  if (masterStep < 1 || masterStep > 50) return "Master step must be 1-50 %.";
  s_fastDs = fastDs; s_slowDs = slowDs; s_masterStep = masterStep;
  prefs.putUShort("fast", fastDs); prefs.putUShort("slow", slowDs); prefs.putInt("mstep", masterStep);
  s_version++;
  return String();
}

template <typename T> static String levelsJson(const T *lv) {
  String j = "[";
  for (int i = 0; i < CHANNELS; i++) { if (i) j += ','; j += String(lv[i]); }
  return j + "]";
}

String saveLimits(const uint8_t pct[CHANNELS]) {
  for (int i = 0; i < CHANNELS; i++) if (pct[i] < 10 || pct[i] > 100) return "Maximums must be 10-100 %.";
  memcpy(s_maxPct, pct, sizeof(s_maxPct));
  prefs.putBytes("chmax", s_maxPct, sizeof(s_maxPct));
  // Apply to what's on stage now, not just the next fade.
  portENTER_CRITICAL(&fmux); const bool eng = f_engaged; float lv[CHANNELS]; memcpy(lv, f_to, sizeof(lv)); const float m = m_now; const bool fading = f_fading; portEXIT_CRITICAL(&fmux);
  if (eng && !fading && dmx::mode() != dmx::Mode::Console)
    for (int i = 0; i < CHANNELS; i++) dmx::set(s_first + i, capOut(i, lv[i] * m / 100.0f));
  s_version++;
  logf("channel maximums saved");
  return "";
}
String limitsJson() {
  String j = "[";
  for (int i = 0; i < CHANNELS; i++) { if (i) j += ","; j += String(s_maxPct[i]); }
  return j + "]";
}

String settingsJson() {
  String j = "{\"first\":" + String(s_first) + ",\"fade\":" + String(s_defaultFade / 10.0, 1);
  j += ",\"fast\":" + String(s_fastDs / 10.0, 1) + ",\"slow\":" + String(s_slowDs / 10.0, 1);
  j += ",\"mstep\":" + String(s_masterStep) + ",\"hback\":" + String(s_handback) + ",\"pwron\":" + String(s_powerOn);
  j += ",\"blinks\":" + String(s_blinks) + ",\"bgrey\":" + String(s_blinkGrey) + ",\"max\":" + limitsJson() + ",\"names\":[";
  for (int i = 0; i < CHANNELS; i++) { if (i) j += ','; j += "\"" + net::jsonEscape(s_chName[i]) + "\""; }
  return j + "]}";
}

// What's on stage before the output cap (levels x brightness, up to 1020).
String rawJson() {
  uint16_t r[CHANNELS];
  portENTER_CRITICAL(&fmux);
  for (int i = 0; i < CHANNELS; i++) r[i] = f_engaged ? (uint16_t)min((long)LEVEL_MAX, lroundf(f_to[i] * m_now / 100.0f)) : dmx::get(s_first + i);
  portEXIT_CRITICAL(&fmux);
  return levelsJson(r);
}

String json(auth::Role role) {
  uint8_t stage[CHANNELS];
  const bool con = dmx::mode() == dmx::Mode::Console;     // console: its levels are what's on stage
  for (int i = 0; i < CHANNELS; i++) stage[i] = con ? dmx::inputLevel(s_first + i) : dmx::get(s_first + i);
  String j = "{\"role\":\"" + String(auth::roleName(role)) + "\"";
  j += ",\"output\":" + String(dmx::output() ? "true" : "false");
  j += ",\"forced\":" + String(dmx::forcedOff() ? "true" : "false");
  j += ",\"active\":" + String(s_active) + ",\"sv\":" + String(s_version);
  j += ",\"master\":" + String(s_master) + ",\"fmode\":\"" + fadeModeName() + "\"";
  j += ",\"mode\":\"" + String(dmx::modeName()) + "\",\"held\":" + String(s_held ? "true" : "false");
  j += ",\"hb\":" + String(dmx::handbacks());
  j += ",\"settings\":" + settingsJson();
  j += ",\"undo\":" + String(s_undoN);
  j += ",\"stage\":" + levelsJson(stage) + ",\"raw\":" + rawJson() + ",\"manual\":" + String(s_manual ? "true" : "false");
  j += ",\"presets\":[";
  for (int n = 1; n <= COUNT; n++) {
    const Preset &s = s_preset[n - 1];
    if (n > 1) j += ',';
    j += "{\"n\":" + String(n) + ",\"name\":\"" + net::jsonEscape(s.name) + "\"";
    j += ",\"levels\":" + levelsJson(s.level);
    j += ",\"fade\":" + (s.fadeDs == FADE_DEFAULT ? String("null") : String(s.fadeDs / 10.0, 1));
    j += ",\"op\":" + String(s.operatorEdit ? "true" : "false");
    j += ",\"edit\":" + String(canEdit(n, role) ? "true" : "false") + "}";
  }
  return j + "]}";
}

}  // namespace presets
