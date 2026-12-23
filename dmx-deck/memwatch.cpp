// ESP32-DMX-Deck — what was happening when free memory dipped (see memwatch.h)
// SPDX-License-Identifier: GPL-3.0-or-later
#include "memwatch.h"
#include "src/webui/webui.h"
#include "src/webui/devlog.h"
#include <esp_heap_caps.h>

namespace memwatch {

static const char *const NAME[COUNT] = {"live update", "live-page command", "house MQTT", "Kasa switch", "presets list"};
static volatile uint32_t s_at[COUNT];      // millis() of the last one (0 = never)
static volatile uint32_t s_bytes[COUNT];

void mark(What w, uint32_t bytes) { s_at[w] = millis(); s_bytes[w] = bytes; }

void after(What w, uint32_t lowBefore, uint32_t startedMs) {
  const uint32_t low = webui::memLowest();
  if (low + 4096 > lowBefore) return;
  char buf[160];
  snprintf(buf, sizeof(buf), "lowest fell from %lu to %lu KB during a %s (%lu ms)", (unsigned long)(lowBefore / 1024),
           (unsigned long)(low / 1024), NAME[w], (unsigned long)(millis() - startedMs));
  devlog::add("memory", buf);
}

void loop(int livePages) {
  static uint32_t noted = 0;
  const uint32_t low = webui::memLowest();
  if (!noted) { noted = low; return; }
  if (low + 4096 > noted) return;
  noted = low;
  const uint32_t now = millis();
  char buf[300];
  int n = snprintf(buf, sizeof(buf), "lowest now %lu KB (free %lu KB, biggest block %lu KB), %d live page(s); last:",
                   (unsigned long)(low / 1024), (unsigned long)(webui::memFree() / 1024),
                   (unsigned long)(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL) / 1024), livePages);
  for (int i = 0; i < COUNT && n < (int)sizeof(buf) - 48; i++) {
    if (!s_at[i]) continue;
    char item[64];
    if (s_bytes[i]) snprintf(item, sizeof(item), " %s (%lu B) %lu ms ago,", NAME[i], (unsigned long)s_bytes[i], (unsigned long)(now - s_at[i]));
    else            snprintf(item, sizeof(item), " %s %lu ms ago,", NAME[i], (unsigned long)(now - s_at[i]));
    n += snprintf(buf + n, sizeof(buf) - n, "%s", item);
  }
  if (n > 0 && buf[n - 1] == ',') buf[n - 1] = 0;
  devlog::add("memory", buf);
}

}  // namespace memwatch
