// ESP32-DMX-Deck — Stage 1a POC: Wi-Fi client, fallback hotspot, mDNS
// Copyright (C) 2026 Matt Elias
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Test plan:
//  1. Fresh board (no saved network): hotspot "DMX-Deck-XXXX" appears
//     (password dmxdeck-setup). Join it; the setup page should pop up, or
//     open http://192.168.4.1/
//  2. Network page: Scan, pick your Wi-Fi, enter the password, Save & connect.
//     Rejoin your phone to that Wi-Fi and open http://dmx-deck.local/
//  3. Enter a wrong password: after ~30 s the hotspot comes back.
//  4. Fix the password from the hotspot; the device joins and the hotspot
//     shuts down once your phone leaves it.
//  5. Power-cycle: it rejoins the saved network on its own.
//
// LED: fast blink = joining, short blip every 2 s = connected,
//      double blink = setup hotspot.

#include <Arduino.h>
#include "net.h"
#include "web.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif
#ifndef LED_BUILTIN
#define LED_BUILTIN 13
#endif

static void updateLed() {
  const uint32_t t = millis();
  bool on;
  switch (net::mode()) {
    case net::Mode::Connecting: on = (t / 100) % 2; break;                          // fast blink
    case net::Mode::Connected:  on = (t % 2000) < 60; break;                        // heartbeat
    default: { uint32_t p = t % 1500; on = p < 100 || (p >= 250 && p < 350); }      // double blink
  }
  digitalWrite(LED_BUILTIN, on);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) delay(10);
  delay(300);
  Serial.print("\r\n========================================\r\n");
  Serial.printf(" ESP32-DMX-Deck  |  Stage 1a: Wi-Fi\r\n Firmware: %s\r\n", FW_VERSION);
  Serial.print("========================================\r\n");

  net::begin();
  web::begin();
}

void loop() {
  net::loop();
  updateLed();

  static uint32_t lastBeat = 0;
  if (millis() - lastBeat >= 30000) {
    lastBeat = millis();
    Serial.printf("[%7.1fs] status: %s, %s, heap %lu KB\r\n", millis() / 1000.0,
                  net::modeName(), net::ip().toString().c_str(),
                  (unsigned long)(ESP.getFreeHeap() / 1024));
  }
  delay(2);
}
