// ESP32-DMX-Deck — TP-Link Kasa "SMART" switches over KLAP v2 (e.g. HS200 hardware 5.26)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Local control with the TP-Link account's login (no cloud at run time). Only the
// login's hash is kept (sha256(sha1(email) + sha1(password))), never the password.
// Blocking calls with short timeouts: run them from a task of their own.
#pragma once
#include <Arduino.h>
#include "kasa_crypto.h"

namespace kasa {

struct Conn {
  String   host;                        // IP address
  bool     ready = false;               // handshake done
  klap::Session s;
  String   cookie;                      // "TP_SESSIONID=..."
  uint32_t expiresAt = 0;               // millis()
  void reset() { ready = false; cookie = ""; }
};

// Read "device_on". Returns false if the switch didn't answer or refused the login
// (err says which, for the log).
bool getOn(Conn &c, const uint8_t auth[32], bool &on, String &err);
// Switch on/off.
bool setOn(Conn &c, const uint8_t auth[32], bool on, String &err);

}  // namespace kasa
