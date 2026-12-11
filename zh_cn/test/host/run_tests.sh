#!/bin/bash
# Host unit tests (no hardware): dictionary round-trip, pattern matching, width lint.
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../../.." && pwd)"
TFT="${TFT_ESPI_DIR:-$HOME/Arduino/libraries/TFT_eSPI}"; mkdir -p "$HERE/build"
g++ -std=gnu++17 -O1 -Wall -Wno-unused -I"$HERE/include" -I"$TFT/Fonts" -I"$ROOT/ESP32-DIV/src/zh_cn" \
  "$HERE/test_i18n.cpp" "$HERE/mock_tft.cpp" "$ROOT/ESP32-DIV/src/zh_cn/TftCn.cpp" "$ROOT/ESP32-DIV/src/zh_cn/I18n.cpp" \
  "$ROOT/ESP32-DIV/src/zh_cn/zh_data.cpp" -o "$HERE/build/test_i18n"
"$HERE/build/test_i18n" "$ROOT/zh_cn/reports/effective_dict.tsv" "$ROOT/zh_cn/reports/width_lint.txt"
