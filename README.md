# ESP32-DMX-Deck

A volunteer-friendly DMX lighting preset controller. An ESP32 with an
isolated DMX shield sits in the DMX line next to an existing lighting
console. An Elgato Stream Deck MK.2 provides one-touch scene buttons, and a
phone-friendly web UI handles setup.

When the console is switched on, the box detects its DMX and steps aside
(listen-only). When the console goes quiet, the box takes over again.

## Hardware

| Part | Notes |
|---|---|
| Adafruit ESP32-S3 Feather, 4 MB flash / 2 MB PSRAM (#5477) | Final build — USB host for the Stream Deck |
| SparkFun ESP32 Thing Plus (original, micro-USB) | Development board for the web UI + DMX stages |
| SparkFun ESP32 Thing Plus DMX to LED Shield (DEV-15110) | Isolated half-duplex RS-485, XLR-3 in/out (wired in parallel) |
| Elgato Stream Deck MK.2 | 15 LCD keys |
| 5 V 3 A supply | Into the shield's 5 V screw terminal; powers everything |

> ⚠️ Never connect a computer to the Feather's USB-C while the 5 V supply is
> connected. Do the first flash with the supply disconnected; after that,
> update over Wi-Fi.

## Repository layout

```
poc/        Proof-of-concept sketches, one per development step
firmware/   The combined firmware (from Stage 5)
scripts/    build.sh, pinned core version, library list
.github/    CI: builds every sketch, publishes releases on v* tags
```

Each sketch folder has a `boards.txt` listing the boards it builds for
(`thingplus`, `feather-s3`).

## Building

Requires [arduino-cli](https://arduino.github.io/arduino-cli/) with the
ESP32 core version in `scripts/core-version.txt`.

```
scripts/build.sh poc/00_hello thingplus
```

Outputs in `build/`:

- `*.bin` — app image, for updating through the web UI (Firmware page)
- `*.merged.bin` — complete image to write at address `0x0` for the first USB flash

## First flash / full reset over USB

> USB flashing the `.merged.bin` writes the whole flash, so it **resets all
> settings** (Wi-Fi, device name, and later scenes and passwords). Use it
> for the first install or a complete reset. For normal updates use the
> Firmware page, which keeps your settings.

Use Chrome or Edge on a computer:

1. Open [ESP Tool (esptool-js)](https://espressif.github.io/esptool-js/) and click **Connect**, then pick the board's serial port.
2. Add the `*.merged.bin` file at address `0x0` and click **Program**.
3. Use the page's console (115200 baud) to watch the serial output.

The Arduino IDE also works if you prefer.

## Wi-Fi setup

On first boot (or when the saved network can't be reached for 30 s) the
device starts an open setup hotspot named `DMX-Deck-XXXX` (no password;
`XXXX` is the end of the board's MAC address). Join it, then open
`http://192.168.4.1/`. Some phones and laptops also pop up the setup page
on their own, but don't count on it (see Known issues). Pick your network on the Network page; after that
the device is at `http://dmx-deck.local/` (the name can be changed).

## Updating over Wi-Fi

Open the **Firmware** page, choose the plain `.bin` file and tap
**Upload & install**. The device restarts into the new version and confirms
it after 30 s of normal running. If the new firmware crashes or resets
before then, the device automatically goes back to the previous version.
The Firmware page also offers **Switch back** to the previous version.

The upload is rejected if the file isn't DMX-Deck firmware, is the
`.merged.bin` USB image, or was built for a different ESP32 model.

## Known issues

- **No automatic "Sign in to network" pop-up on recent Android** (seen on
  Android 17 / Galaxy S24). The hotspot answers every DNS lookup with its
  own address and redirects the usual OS check URLs (`/generate_204`,
  `/hotspot-detect.html`, `/connecttest.txt`, ...), and also answers RFC 8908
  captive-portal API requests, but this Android version reports
  "connected without internet" and never shows the prompt. Opening
  `http://192.168.4.1/` by hand always works, and Windows shows its
  sign-in page once it has no other internet connection. Build with `-DCAPTIVE_DIAG=1`
  to log every DNS lookup and HTTP request on the hotspot if you want to
  dig into it — contributions welcome.

## Development stages

0. Toolchain + hello sketch ✅
1. Web UI, Wi-Fi (with fallback hotspot), OTA updates, settings, login ← **current**
2. DMX transmit, listen, gap-listening, automatic console hand-off, fades
3. Stream Deck over USB host (S3 only)
4. Port to the ESP32-S3 Feather
5. Integration, one feature at a time, then a soak test

## Licence

GPL-3.0-or-later — see [LICENSE](LICENSE). Uses esp_dmx (MIT), JPEGENC
(Apache-2.0), ESPAsyncWebServer (LGPL-3.0) and the Arduino-ESP32 core
(LGPL-2.1). The web UI styling is adapted from the AgOpenGPS
[Firmware_Teensy_AiO](https://github.com/m-elias/Firmware_Teensy_AiO_26)
touch-friendly pages (GPLv3, © AOG Group).
