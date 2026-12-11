#!/bin/bash
# Install the exact tool-chain used for the official v1.7.2 firmware (Arduino-ESP32 2.0.10, IDF 4.4.5)
# and the libraries it needs.  Linux / macOS / WSL / Git-Bash.  Needs: arduino-cli, git, unzip, python3.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
LIBS="${ARDUINO_LIBS:-$HOME/Arduino/libraries}"; mkdir -p "$LIBS"
arduino-cli config init 2>/dev/null || true
arduino-cli config add board_manager.additional_urls https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32@2.0.10
pip install --user pyserial 2>/dev/null || true
cd "$LIBS"
# libraries shipped inside the repo (patched upstream copies)
unzip -oq "$ROOT/Libraries/TFT_eSPI-master.zip"
unzip -oq "$ROOT/Libraries/SmartRC-CC1101-Driver-Lib-master.zip"
cp "$ROOT/Libraries/User_Setup v2.h" TFT_eSPI-master/User_Setup.h          # ESP32-DIV V2 LCD / pins
clone() { [ -d "$2" ] || git clone --depth 1 ${3:+--branch $3} "https://github.com/$1" "$2"; }
clone h2zero/NimBLE-Arduino     NimBLE-Arduino 1.4.2
clone kosme/arduinoFFT          arduinoFFT v1.6.1            # 1.x API (arduinoFFT class) is required
clone nRF24/RF24                RF24
clone adafruit/Adafruit_BusIO   Adafruit_BusIO
clone adafruit/Adafruit-PN532   Adafruit_PN532
clone crankyoldgit/IRremoteESP8266 IRremoteESP8266
clone xreef/PCF8574_library     PCF8574_library
clone PaulStoffregen/XPT2046_Touchscreen XPT2046_Touchscreen
clone sui77/rc-switch           rc-switch
clone bblanchon/ArduinoJson     ArduinoJson v6.21.5          # v6 API
echo "tool-chain ready"
