#!/bin/bash
# Build and run the host preview renderer, convert PPM -> PNG. Needs g++, python3 + Pillow.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../../.." && pwd)"
TFT="${TFT_ESPI_DIR:-$HOME/Arduino/libraries/TFT_eSPI}"           # for the stock font sources only
OUT="${OUT:-$ROOT/zh_cn/preview}"; mkdir -p "$OUT" "$HERE/build"
g++ -std=gnu++17 -O1 -Wall -Wno-unused -Wno-narrowing -I"$HERE/include" -I"$TFT/Fonts" -I"$ROOT/ESP32-DIV/src/zh_cn" \
  "$HERE/preview.cpp" "$HERE/mock_tft.cpp" "$ROOT/ESP32-DIV/src/zh_cn/TftCn.cpp" "$ROOT/ESP32-DIV/src/zh_cn/I18n.cpp" \
  "$ROOT/ESP32-DIV/src/zh_cn/zh_data.cpp" -o "$HERE/build/preview"
OUT="$OUT" "$HERE/build/preview"
python3 - "$OUT" <<'PY'
import sys, glob
from PIL import Image
for p in glob.glob(sys.argv[1] + '/*.ppm'):
    Image.open(p).save(p[:-4] + '.png'); __import__('os').remove(p)
PY
