// ESP32-DMX-Deck — DMX512 output (Stage 2a)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Sends DMX512 through the shield's RS-485 transceiver from its own task, so
// Wi-Fi, scans and web pages can't make the output stutter.
//
// Output is OFF after every start-up: the transceiver stays in receive mode
// and nothing is sent until output is switched on. This keeps the device
// from fighting a console that is driving the same DMX line.
#pragma once
#include <Arduino.h>

namespace dmx {

constexpr int UNIVERSE = 512;

void begin();

void setOutput(bool on);
bool output();

void    set(int ch, uint8_t v);          // ch 1-512
uint8_t get(int ch);
void    setAll(uint8_t v);               // every channel

// Channel walk: each channel from `first` to `last` goes to full in turn for
// stepMs, on top of the current levels (so a master/dimmer channel set by a
// slider stays up). walkChannel() is the channel at full now (0 = no walk).
void walkStart(int first, int last, uint32_t stepMs);
void walkStop();
int  walkChannel();

// Called by the DMX task before every frame (~40 times a second), e.g. to
// step a fade. Keep it short; it runs on the DMX task.
void setFrameHook(void (*hook)(uint32_t nowMs));

int   frameSlots();                      // channels sent per frame
float framesPerSecond();

}  // namespace dmx
