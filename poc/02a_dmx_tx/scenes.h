// ESP32-DMX-Deck — scenes and DMX channel settings
// SPDX-License-Identifier: GPL-3.0-or-later
//
// 8 scenes of 16 channel levels. Scene 1 is Off (all zero, fixed).
// Scenes use 16 consecutive DMX channels from the "first channel" setting.
// Recall is instant for now; fades come in Stage 2e.
#pragma once
#include <Arduino.h>
#include "auth.h"

namespace scenes {

constexpr int COUNT    = 8;
constexpr int CHANNELS = 16;
constexpr int SCENE_NAME_MAX = 14;      // fits 2 lines on a 72 px deck key
constexpr int CHNAME_MAX = 12;
constexpr uint16_t FADE_DEFAULT = 0xFFFF;   // scene uses the default fade time

struct Scene {
  char     name[SCENE_NAME_MAX + 1];
  uint8_t  level[CHANNELS];
  uint16_t fadeDs;                // tenths of a second, or FADE_DEFAULT
  uint8_t  operatorEdit;          // 1 = operators may edit
};

void begin();

const Scene &get(int n);          // n = 1..COUNT
bool canEdit(int n, auth::Role role);

// Save a scene. operatorEdit < 0 = leave unchanged (operators can't change it).
// Returns "" or a message for the user.
String save(int n, const String &name, const uint8_t *levels, uint16_t fadeDs,
            int operatorEdit, auth::Role role);

void recall(int n);               // sets the 16 channels right away
int  active();                    // last recalled scene, 0 = none
void setActive(int n);            // e.g. a scene saved while previewed on stage
uint32_t version();               // changes whenever a scene or setting is saved

// DMX settings
int    firstChannel();            // scenes use firstChannel() .. +15
String channelName(int i);        // i = 0..15, "" = unnamed
uint16_t defaultFadeDs();
String saveSettings(int first, const String names[CHANNELS], uint16_t defaultFadeDs);

String json(auth::Role role);     // scene list for the web page
String settingsJson();            // first channel, names, default fade

}  // namespace scenes
