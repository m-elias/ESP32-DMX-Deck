// ESP32-DMX-Deck — deck key images
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Draws a 72x72 Stream Deck key: the scene name centred in bold, wrapped to
// 2 lines (3 at a smaller size if needed), and encodes it as JPEG, the
// format the MK.2 takes. Until the deck arrives the Scenes page can show
// these images so names can be checked for fit and readability.
#pragma once
#include <Arduino.h>

namespace keys {

constexpr int SIZE = 72;

enum class Look : uint8_t { Inactive, Active };

// Renders into `out` (capacity `cap`). Returns the JPEG size, 0 on error.
// `micros` (optional) receives the time taken.
size_t render(const char *text, Look look, uint8_t *out, size_t cap, uint32_t *micros = nullptr);

}  // namespace keys
