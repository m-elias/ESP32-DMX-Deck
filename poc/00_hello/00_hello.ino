// ESP32-DMX-Deck — Stage 0 POC: hello / board check
// Copyright (C) 2026 Matt Elias
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Purpose: prove the toolchain + flashing path works and report what the
// board actually has (chip, flash, PSRAM, MAC, reset reason).
// Test: serial monitor at 115200 shows the banner, then a heartbeat line
// every 5 s while the on-board LED blinks once per second.

#include <Arduino.h>
#include <esp_chip_info.h>
#include <esp_system.h>
#include <esp_mac.h>
#include <esp_flash.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

#ifndef LED_BUILTIN
#define LED_BUILTIN 13  // Thing Plus + Feather S3 both use GPIO13 for the red LED
#endif

static const char *resetReasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:  return "power-on";
    case ESP_RST_SW:       return "software restart";
    case ESP_RST_PANIC:    return "crash (panic)";
    case ESP_RST_INT_WDT:  return "interrupt watchdog";
    case ESP_RST_TASK_WDT: return "task watchdog";
    case ESP_RST_WDT:      return "other watchdog";
    case ESP_RST_BROWNOUT: return "brownout (power dip)";
    case ESP_RST_DEEPSLEEP:return "deep sleep wake";
    case ESP_RST_EXT:      return "reset pin";
    default:               return "unknown";
  }
}

void printBanner() {
  esp_chip_info_t chip;
  esp_chip_info(&chip);
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_STA);

  Serial.println();
  Serial.println(F("======================================"));
  Serial.println(F(" ESP32-DMX-Deck  |  Stage 0: hello"));
  Serial.printf (" Firmware:   %s (built %s %s)\r\n", FW_VERSION, __DATE__, __TIME__);
  Serial.println(F("--------------------------------------"));
  Serial.printf (" Chip:       %s v%d.%d, %d core(s) @ %lu MHz\r\n",
                 ESP.getChipModel(), chip.revision / 100, chip.revision % 100, chip.cores,
                 (unsigned long)ESP.getCpuFreqMHz());
  uint32_t physFlash = 0;
  esp_flash_get_physical_size(NULL, &physFlash);
  Serial.printf (" Flash:      %lu MB physical (%lu MB in build settings)\r\n",
                 (unsigned long)(physFlash / (1024 * 1024)),
                 (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf (" PSRAM:      %lu KB\r\n", (unsigned long)(ESP.getPsramSize() / 1024));
  Serial.printf (" Free heap:  %lu KB\r\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  Serial.printf (" Sketch:     %lu KB used, %lu KB free for OTA\r\n",
                 (unsigned long)(ESP.getSketchSize() / 1024),
                 (unsigned long)(ESP.getFreeSketchSpace() / 1024));
  Serial.printf (" Wi-Fi MAC:  %02X:%02X:%02X:%02X:%02X:%02X\r\n",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.printf (" Reset:      %s\r\n", resetReasonText(esp_reset_reason()));
  Serial.println(F("======================================"));
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  // Give a USB-serial monitor a moment to attach (native-USB boards like the S3)
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 3000) { delay(10); }
  delay(500);
  printBanner();
}

void loop() {
  static uint32_t lastBlink = 0, lastBeat = 0;
  static bool led = false;
  uint32_t now = millis();

  if (now - lastBlink >= 500) {
    lastBlink = now;
    led = !led;
    digitalWrite(LED_BUILTIN, led);
  }
  if (now - lastBeat >= 5000) {
    lastBeat = now;
    Serial.printf("[%7lus] alive, free heap %lu KB\r\n",
                  (unsigned long)(now / 1000), (unsigned long)(ESP.getFreeHeap() / 1024));
  }
}
