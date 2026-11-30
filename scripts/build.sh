#!/usr/bin/env bash
# ESP32-DMX-Deck build helper
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Usage: scripts/build.sh <sketch-dir> <board> [version]
#   board: thingplus | feather-s3
# Output: build/<sketch>-<board>-<version>.bin        (app only — for web/OTA update)
#         build/<sketch>-<board>-<version>.merged.bin (full image at 0x0 — first USB flash)
# Extra compiler defines can be passed in EXTRA_FLAGS, e.g.
#   EXTRA_FLAGS="-DOTA_TEST_CRASH" scripts/build.sh poc/01b_ota thingplus v0.2.0-crashtest
set -euo pipefail

SKETCH_DIR="${1:?sketch dir}"
BOARD="${2:?board: thingplus | feather-s3}"
VERSION="${3:-$(git -C "$(dirname "$0")/.." describe --tags --always --dirty 2>/dev/null || echo dev)}"

case "$BOARD" in
  thingplus)  FQBN="esp32:esp32:esp32thing_plus" ;;  # 16 MB flash confirmed
  feather-s3) FQBN="esp32:esp32:adafruit_feather_esp32s3:CDCOnBoot=cdc" ;;
  *) echo "unknown board '$BOARD'" >&2; exit 1 ;;
esac

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NAME="$(basename "$SKETCH_DIR")"
TMP="$ROOT/build/tmp-$NAME-$BOARD"
mkdir -p "$ROOT/build" "$TMP"

arduino-cli compile \
  --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=-DFW_VERSION=\"$VERSION\" ${EXTRA_FLAGS:-}" \
  --output-dir "$TMP" \
  "$SKETCH_DIR"

cp "$TMP/$NAME.ino.bin"        "$ROOT/build/$NAME-$BOARD-$VERSION.bin"
cp "$TMP/$NAME.ino.merged.bin" "$ROOT/build/$NAME-$BOARD-$VERSION.merged.bin"
echo "Built: build/$NAME-$BOARD-$VERSION.bin (+ .merged.bin)"
