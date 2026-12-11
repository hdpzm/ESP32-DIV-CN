// Layout-faithful preview renderer: re-creates the firmware's screen drawing code (same coordinates,
// fonts, colours, icons) on a host framebuffer and runs it through the REAL TftCn / I18n sources.
// Output: PPM files (converted to PNG by make_previews.sh).
#include <TFT_eSPI.h>
#include "TftCn.h"
#include "../../../ESP32-DIV/icon.h"
#include <string>

static TftCn tft;
static const uint16_t BG = 0x20e4, FG = 0x3166, ICON = 0xFBE4, TEXT = 0xFFFF, LINE = 0x8410, DIM = 0x8410, GREEN = 0x07E0, WARN = 0xFBE4;
static const int W = 240;

static void statusBar() {
  tft.fillRect(0, 0, W, 20, BG);
  tft.setTextFont(1); tft.setTextSize(1); tft.setTextColor(TEXT, BG);
  tft.drawRect(W - 30, 5, 22, 10, TEXT); tft.fillRect(W - 28, 7, 14, 6, GREEN);
  tft.setCursor(8, 6); tft.print("W:3 B:7  36C");
  tft.drawFastHLine(0, 20, W, LINE);
}

static void mainMenu(int sel) {
  static const char* items[8] = {"WiFi", "2.4GHz", "More", "Settings", "Bluetooth", "SubGHz", "Tools", "About"};
  static const unsigned char* icons[8] = {bitmap_icon_wifi, bitmap_icon_jammer, bitmap_icon_dialog, bitmap_icon_setting, bitmap_icon_spoofer, bitmap_icon_analyzer, bitmap_icon_stat, bitmap_icon_question};
  tft.fillScreen(BG); tft.setTextFont(2);
  for (int i = 0; i < 8; i++) {
    int col = i / 4, row = i % 4, x = col == 0 ? 10 : 10 + 110, y = 30 + row * 75;
    tft.fillRoundRect(x, y, 100, 60, 5, FG); tft.drawRoundRect(x, y, 100, 60, 5, i == sel ? ICON : LINE);
    tft.drawBitmap(x + 42, y + 10, icons[i], 16, 16, ICON);
    tft.setTextColor(TEXT, FG);
    int tw = tft.textWidth(items[i]);
    tft.setCursor(x + (100 - tw) / 2, y + 30); tft.print(items[i]);
  }
  statusBar();
}

static void listMenu(const char* const* items, int n, int sel, bool paged) {
  tft.fillScreen(BG); tft.setTextFont(2); tft.setTextSize(1);
  for (int i = 0; i < n; i++) {
    bool back = (!paged && i == n - 1);
    int y = back ? tft.height() - 30 : 30 + i * 30;
    if (i == sel) tft.fillRect(0, y, tft.width(), 28, BG);
    tft.setTextColor(i == sel ? ICON : TEXT, BG);
    tft.drawBitmap(10, y, i == n - 1 && !paged ? bitmap_icon_go_back : bitmap_icon_wifi, 16, 16, i == sel ? ICON : TEXT);
    tft.setCursor(30, y);
    if (!back) tft.print("| ");
    tft.print(items[i]);
  }
  if (paged) {
    int y = 280;
    tft.setTextColor(TEXT, BG); tft.drawBitmap(10, y + 6, bitmap_icon_go_back, 16, 16, TEXT);
    tft.setCursor(30, y + 6); tft.print("Main Menu");
    const char* l = "Next Page"; int tw = tft.textWidth(l);
    tft.setCursor(W - 10 - 16 - 4 - tw, y + 6); tft.print(l);
    tft.drawBitmap(W - 26, y + 6, bitmap_icon_navigate_right2, 16, 16, TEXT);
  }
  statusBar();
}

static void gridMenu() {   // "More" -> other grid
  static const char* names[6] = {"IR Remote", "RFID/NFC", "GPS", "Main Menu", "Serial Monitor", "SD File Manager"};
  tft.fillScreen(BG); tft.setTextFont(2);
  for (int i = 0; i < 6; i++) {
    int x = (i % 2) ? 120 : 10, y = 30 + (i / 2) * 75;
    tft.fillRoundRect(x, y, 100, 60, 5, FG); tft.drawRoundRect(x, y, 100, 60, 5, LINE);
    tft.drawBitmap(x + 42, y + 10, bitmap_icon_wifi, 16, 16, ICON);
    tft.setTextColor(TEXT, FG);
    tft.setTextDatum(TC_DATUM); tft.drawString(names[i], x + 50, y + 30, 2); tft.setTextDatum(TL_DATUM);
  }
  statusBar();
}

static void button(int x, int y, int w, int h, const char* label, bool primary) {
  tft.fillRoundRect(x, y, w, h, 6, primary ? ICON : FG); tft.drawRoundRect(x, y, w, h, 6, LINE);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(primary ? BG : TEXT, primary ? ICON : FG);
  tft.drawString(label, x + w / 2, y + h / 2, 2); tft.setTextDatum(TL_DATUM);
}

static void settingsScreen(bool zh) {
  tft.fillScreen(BG); statusBar();
  tft.setTextFont(2); tft.setTextColor(TEXT, BG); tft.setCursor(12, 26); tft.print("Settings");
  const char* items[6] = {"Brightness", "Theme", "Accent", "NeoPixel", "Auto Scan", "Language"};
  for (int i = 0; i < 6; i++) {
    int y = 26 + 16 + 6 + i * 36;
    if (i == 5) tft.fillRect(0, y, 3, 32, ICON);
    tft.setTextColor(TEXT, BG); tft.setCursor(12, y + 10); tft.print(items[i]);
    tft.drawLine(12, y + 31, W - 12, y + 31, LINE);
    if (i == 0) { tft.drawRoundRect(110, y + 8, 70, 16, 8, LINE); tft.fillRoundRect(110, y + 8, 40, 16, 8, ICON); tft.setCursor(190, y + 10); tft.print(" 80"); }
    if (i == 1) { tft.setCursor(150, y + 10); tft.print("[Dark]"); tft.setCursor(196, y + 10); tft.print("Light"); }
    if (i == 2) { tft.setCursor(130, y + 10); tft.print("Orange"); tft.fillRoundRect(W - 30, y + 7, 18, 18, 4, ICON); }
    if (i == 3 || i == 4) { tft.drawRoundRect(W - 56, y + 9, 34, 14, 7, LINE); tft.setCursor(W - 82, y + 11); tft.print("OFF"); }
    if (i == 5) { tft.setCursor(104, y + 10); tft.print(zh ? "English" : "[English]"); tft.setCursor(168, y + 10); tft.print(zh ? "[中文]" : "中文"); }
  }
  button(12, 288, 108, 24, "Back", false); button(124, 288, 104, 24, "Save", true);
}

static void aboutScreen() {
  tft.fillScreen(BG); statusBar();
  tft.setTextFont(2); tft.setTextColor(ICON, BG); tft.setCursor(16, 40); tft.print("ESP32-DIV");
  tft.setTextFont(1); tft.setTextColor(DIM, BG); tft.setCursor(16, 60); tft.print("by "); tft.print("CiferTech"); tft.print(" - "); tft.print("v1.7.2");
  tft.drawFastHLine(12, 78, 216, LINE);
  const char* lab[4] = {"Board", "Mail", "GitHub", "Web"}; const char* val[4] = {"ESP32-DIV V2", "cifertech@...", "cifertech/ESP32-DIV", "cifertech.net"};
  for (int i = 0; i < 4; i++) { int y = 96 + i * 22; tft.setTextColor(DIM, BG); tft.setCursor(16, y); tft.print(lab[i]); tft.setTextColor(TEXT, BG); tft.setCursor(80, y); tft.print(val[i]); }
  tft.setTextColor(DIM, BG); tft.setCursor(16, 300); tft.print("SELECT / tap to go back");
}

static void logScreen() {   // terminal-style feature screen (font 1)
  tft.fillScreen(BG); statusBar();
  tft.setTextFont(1); tft.setTextSize(1);
  const char* lines[] = {"[!] Scanning Stopped", "[*] Checking for Suspicious Networks", "[!] Hidden SSID Detected!", "[+] Scan done  ", "[*] Starting deauth monitor",
                         "[+] ESB sniffer ready", "[*] Waiting for HID traffic...", "[+] Logging to SD", "[!] No SD card", "Page 2/5", "Channel: 6   RSSI: -48"};
  int y = 28;
  for (const char* l : lines) { tft.setTextColor(strncmp(l, "[!", 2) == 0 ? WARN : (strncmp(l, "[+", 2) == 0 ? GREEN : TEXT), BG); tft.setCursor(6, y); tft.print(l); y += 12; }
  tft.setTextColor(TEXT, BG); tft.setCursor(6, y); tft.print("Device: "); tft.print("Galaxy Watch 4"); y += 12;
  tft.setCursor(6, y); tft.print("Found "); tft.print("12"); y += 12;
  button(6, 280, 70, 24, "Start", true); button(84, 280, 70, 24, "Stop", false); button(162, 280, 70, 24, "Back", false);
}

static void wifiScan() {
  tft.fillScreen(BG); statusBar();
  tft.setTextFont(2); tft.setTextColor(TEXT, BG); tft.setCursor(8, 28); tft.print("Networks:");
  tft.setTextFont(1);
  const char* ss[] = {"HomeNet-5G", "TP-LINK_A1B2", "中文热点", "CMCC-xyz"};
  for (int i = 0; i < 4; i++) { int y = 52 + i * 40; tft.fillRoundRect(6, y, 228, 36, 4, FG); tft.setTextColor(TEXT, FG);
    tft.setCursor(12, y + 5); tft.print("SSID: "); tft.print(ss[i]); tft.setCursor(12, y + 15); tft.print("BSSID: "); tft.print("A4:2B:B0:11:22:33");
    tft.setCursor(12, y + 25); tft.print("Channel: "); tft.print("6"); tft.print("  Signal: "); tft.print("-48"); }
  button(6, 280, 70, 24, "Scan", true); button(84, 280, 70, 24, "Select", false); button(162, 280, 70, 24, "Back", false);
}

static void save(const char* name) { char p[256]; snprintf(p, sizeof p, "%s/%s_%s.ppm", getenv("OUT") ? getenv("OUT") : ".", name, i18n::isZh() ? "zh" : "en"); tft.savePPM(p, 2); printf("wrote %s\n", p); }

int main() {
  for (int zh = 1; zh >= 0; zh--) {
    i18n::setLang(zh ? i18n::LANG_ZH : i18n::LANG_EN, false);
    mainMenu(3); save("01_main_menu");
    static const char* wifi0[] = {"Packet Monitor", "Beacon Spammer", "WiFi Deauther", "Probe Request Flood", "Deauth Detector", "WiFi Scanner", "Captive Portal", "Hidden SSID Revealer"};
    listMenu(wifi0, 8, 1, true); save("02_wifi_menu");
    static const char* bt[] = {"BLE Jammer", "BLE Spoofer", "Sour Apple", "AirTag Spoofer", "AirTag Sniffer", "Sniffer", "BLE Scanner", "BLE Rubber Ducky"};
    listMenu(bt, 8, 6, true); save("03_bluetooth_menu");
    static const char* sg[] = {"Replay Attack", "SubGHz Jammer", "De Bruijn / Brute", "Jamming Detector", "Saved Profile", "Back to Main Menu"};
    listMenu(sg, 6, 0, false); save("04_subghz_menu");
    gridMenu(); save("05_more_menu");
    settingsScreen(zh); save("06_settings");
    aboutScreen(); save("07_about");
    logScreen(); save("08_log_buttons");
    wifiScan(); save("09_wifi_scan");
  }
  return 0;
}
