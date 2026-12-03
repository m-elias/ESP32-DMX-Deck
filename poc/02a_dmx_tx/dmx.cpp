// ESP32-DMX-Deck — DMX512 output (Stage 2a)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Frame: BREAK (line low >= 88 us) + MARK AFTER BREAK (high >= 8 us) +
// start code 0 + channel bytes, at 250 kbit/s 8N2. The break is made by
// inverting the UART's TX line for a moment, so the whole frame uses the
// hardware UART and needs no bit-banging.
#include "dmx.h"
#include <HardwareSerial.h>
#include <driver/uart.h>

namespace dmx {

// SparkFun Thing Plus DMX shield wiring (see README / spec)
#if CONFIG_IDF_TARGET_ESP32S3
static constexpr int PIN_RX = 38, PIN_TX = 39, PIN_EN = 43;   // Adafruit ESP32-S3 Feather
#else
static constexpr int PIN_RX = 16, PIN_TX = 17, PIN_EN = 21;   // SparkFun ESP32 Thing Plus
#endif
static constexpr uart_port_t PORT        = UART_NUM_2;
static constexpr uint32_t    BREAK_US    = 120;   // spec min 88
static constexpr uint32_t    MAB_US      = 16;    // spec min 8
static constexpr uint32_t    PERIOD_MS   = 25;    // ~40 frames/s (longer if the frame needs it)
static constexpr int         MIN_SLOTS   = 24;

static HardwareSerial uart(2);
static portMUX_TYPE   mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t        s_levels[UNIVERSE + 1];   // [0] = start code (always 0)
static volatile bool  s_on = false;
static volatile int   s_highest = MIN_SLOTS;    // highest channel used so far
static volatile int   s_walkFirst = 0, s_walkLast = 0, s_walkCh = 0;
static volatile uint32_t s_walkStep = 2000, s_walkStart = 0;
static volatile float s_fps = 0;
static void (*s_hook)(uint32_t) = nullptr;

// ---- input ----
// A BREAK marks the start of each frame, so bytes collected up to the next
// BREAK are one complete frame: start code, then the channel levels.
static uint8_t           s_rx[UNIVERSE + 8];
static int               s_rxIdx = 0;
static uint8_t           s_in[UNIVERSE + 1];
static volatile int      s_inSlots = 0;
static volatile uint32_t s_inFrames = 0, s_inLastMs = 0, s_inBad = 0, s_inErr = 0;
static volatile bool     s_inEver = false;
static volatile float    s_inFps = 0;

static void rxDrain() {
  while (uart.available()) {
    int c = uart.read();
    if (s_rxIdx < (int)sizeof(s_rx)) s_rx[s_rxIdx++] = (uint8_t)c;
  }
}
static void rxError(hardwareSerial_error_t e) {
  if (e != UART_BREAK_ERROR) { s_inErr++; return; }
  rxDrain();                                    // the rest of the frame that just ended
  if (!s_on && s_rxIdx > 1) {
    if (s_rx[0] == 0) {
      int slots = s_rxIdx - 1;
      if (slots > UNIVERSE) slots = UNIVERSE;
      portENTER_CRITICAL(&mux);
      memcpy(s_in + 1, s_rx + 1, slots);
      portEXIT_CRITICAL(&mux);
      s_inSlots = slots; s_inFrames++; s_inLastMs = millis(); s_inEver = true;
    } else {
      s_inBad++;
    }
  }
  s_rxIdx = 0;
}

static void logf(const char *fmt, ...) {
  char buf[128];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%7.1fs] dmx: %s\r\n", millis() / 1000.0, buf);
}

static void noteChannel(int ch) { if (ch > s_highest) s_highest = ch > UNIVERSE ? UNIVERSE : ch; }

static void sendFrame(int slots) {
  static uint8_t frame[UNIVERSE + 1];
  portENTER_CRITICAL(&mux);
  memcpy(frame, s_levels, slots + 1);
  portEXIT_CRITICAL(&mux);
  frame[0] = 0;
  if (s_walkCh >= 1 && s_walkCh <= slots) frame[s_walkCh] = 255;

  uart_set_line_inverse(PORT, UART_SIGNAL_TXD_INV);   // BREAK
  delayMicroseconds(BREAK_US);
  uart_set_line_inverse(PORT, 0);                     // MARK AFTER BREAK
  delayMicroseconds(MAB_US);
  uart.write(frame, slots + 1);
  uart.flush();                                       // wait until the last stop bit is out
}

static void txTask(void *) {
  TickType_t last = xTaskGetTickCount();
  uint32_t frames = 0, windowStart = millis();
  for (;;) {
    if (s_hook) s_hook(millis());            // fades, master level

    // Channel walk
    if (s_walkFirst) {
      uint32_t i = (millis() - s_walkStart) / s_walkStep;
      int ch = s_walkFirst + (int)(i % (uint32_t)(s_walkLast - s_walkFirst + 1));
      if (ch != s_walkCh) { s_walkCh = ch; }
    } else {
      s_walkCh = 0;
    }

    if (s_on) {
      sendFrame(s_highest);
      frames++;
    } else if (digitalRead(PIN_EN)) {
      digitalWrite(PIN_EN, LOW);              // output just switched off: stop driving the line
    }
    uint32_t now = millis();
    if (now - windowStart >= 1000) {
      static uint32_t lastIn = 0;
      s_fps = frames * 1000.0f / (now - windowStart);
      s_inFps = (s_inFrames - lastIn) * 1000.0f / (now - windowStart);
      lastIn = s_inFrames;
      frames = 0; windowStart = now;
    }
    // A full 512-channel frame takes ~23 ms; never start the next one early.
    const uint32_t needMs = (uint32_t)(s_highest + 1) * 44 / 1000 + 1;
    vTaskDelayUntil(&last, pdMS_TO_TICKS(needMs + 2 > PERIOD_MS ? needMs + 2 : PERIOD_MS));
  }
}

void begin() {
  pinMode(PIN_EN, OUTPUT);
  digitalWrite(PIN_EN, LOW);                  // receive mode: not driving the line
  memset(s_levels, 0, sizeof(s_levels));
  uart.setTxBufferSize(UNIVERSE + 64);
  uart.setRxBufferSize(2048);
  uart.begin(250000, SERIAL_8N2, PIN_RX, PIN_TX);
  uart.onReceive([]() { rxDrain(); });          // bytes as they arrive
  uart.onReceiveError(rxError);                 // BREAK = frame boundary
  xTaskCreatePinnedToCore(txTask, "dmx_tx", 4096, nullptr, 5, nullptr, 1);
  logf("ready on RX %d / TX %d / EN %d; output OFF until switched on", PIN_RX, PIN_TX, PIN_EN);
}

void setOutput(bool on) {
  if (on == s_on) return;
  if (on) { digitalWrite(PIN_EN, HIGH); s_on = true; }
  else    { s_on = false; }   // the DMX task releases the line after its current frame
  logf("output %s", on ? "ON" : "OFF (transceiver back to receive)");
}
bool output() { return s_on; }

void set(int ch, uint8_t v) {
  if (ch < 1 || ch > UNIVERSE) return;
  portENTER_CRITICAL(&mux);
  s_levels[ch] = v;
  portEXIT_CRITICAL(&mux);
  noteChannel(ch);
}
uint8_t get(int ch) { return (ch < 1 || ch > UNIVERSE) ? 0 : s_levels[ch]; }

void setAll(uint8_t v) {
  portENTER_CRITICAL(&mux);
  memset(s_levels + 1, v, UNIVERSE);
  portEXIT_CRITICAL(&mux);
}

void walkStart(int first, int last, uint32_t stepMs) {
  if (first < 1) first = 1;
  if (last > UNIVERSE) last = UNIVERSE;
  if (last < first) last = first;
  noteChannel(last);
  s_walkStep = stepMs < 200 ? 200 : stepMs;
  s_walkStart = millis();
  s_walkLast = last;
  s_walkFirst = first;
  logf("channel walk %d-%d, %lu ms each", first, last, (unsigned long)s_walkStep);
}
void walkStop()    { if (s_walkFirst) logf("channel walk stopped"); s_walkFirst = 0; }
int  walkChannel() { return s_walkCh; }

void setFrameHook(void (*hook)(uint32_t)) { s_hook = hook; }

uint8_t  inputLevel(int ch)  { return (ch < 1 || ch > UNIVERSE) ? 0 : s_in[ch]; }
int      inputSlots()        { return s_inSlots; }
float    inputFps()          { return inputAgeMs() > 1000 ? 0 : s_inFps; }
uint32_t inputAgeMs()        { return s_inEver ? millis() - s_inLastMs : UINT32_MAX; }
uint32_t inputBadFrames()    { return s_inBad; }
uint32_t inputErrors()       { return s_inErr; }

int   frameSlots()      { return s_highest; }
float framesPerSecond() { return s_on ? s_fps : 0; }

}  // namespace dmx
