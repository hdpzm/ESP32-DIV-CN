#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Re-apply the zh-CN integration to an (updated) upstream ESP32-DIV checkout.

    python3 zh_cn/tools/apply_integration.py [path/to/ESP32-DIV/sketch]   (default: ./ESP32-DIV)

Every edit is an anchored text replacement, so it keeps working when upstream moves code around.
An edit whose anchor cannot be found is reported as  MISSING  - fix those by hand (see docs/MIGRATION.md).
Already-applied edits are skipped, so the script is idempotent.
"""
import os, re, sys

SK = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else 'ESP32-DIV')
Z = ' // zh-CN'
WIDGET = '// ---- zh-CN: language row (English / 中文) ----------------------------------\nstatic Rect rLangEn() {\n  Rect r = rowRect(5);\n  int right = r.x + r.w - 6;\n  tft.setTextFont(2);\n  int wZ = (int)tft.textWidth("[中文]");\n  int wE = (int)tft.textWidth("[English]");\n  return makeRect(right - wZ - 6 - wE, r.y + 8, wE, r.h - 16);\n}\nstatic Rect rLangZh() {\n  Rect r = rowRect(5);\n  int right = r.x + r.w - 6;\n  tft.setTextFont(2);\n  int wZ = (int)tft.textWidth("[中文]");\n  return makeRect(right - wZ, r.y + 8, wZ, r.h - 16);\n}\nstatic void drawLangWidget(i18n::Lang l, bool) {\n  tft.startWrite();\n  wipeSwitchWidgetArea(5);\n  Rect r = rowRect(5);\n  int ty = r.y + (r.h / 2 - 6);\n  setLabelFont();\n  const char* enLabel = (l == i18n::LANG_EN) ? "[English]" : "English";\n  const char* zhLabel = (l == i18n::LANG_ZH) ? "[中文]" : "中文";\n  Rect e = rLangEn(), z = rLangZh();\n  int wE = (int)tft.textWidth(enLabel), wZ = (int)tft.textWidth(zhLabel);\n  tft.setTextColor(textStrong, UI_BG);\n  tft.setCursor(e.x + e.w - wE, ty); tft.print(enLabel);\n  tft.setCursor(z.x + z.w - wZ, ty); tft.print(zhLabel);\n  tft.endWrite();\n}\nstatic void drawLanguage(i18n::Lang l, bool selected) {\n  drawCardStatic(5, selected);\n  drawLangWidget(l, selected);\n}\n\n'
INC = '#include "src/zh_cn/TftCn.h"  // zh-CN: localised TFT_eSPI\n'

def edit(fn, pairs):
    path = os.path.join(SK, fn)
    s = open(path, encoding='utf-8').read()
    for old, new, cnt in pairs:
        n = s.count(old)
        if n == 0 and s.count(new) >= 1:
            print(f'  skip     {fn}: already applied: {old[:60]!r}'); continue
        if n != cnt:
            print(f'  MISSING  {fn}: expected {cnt} x, found {n} x: {old[:70]!r}'); continue
        s = s.replace(old, new)
        print(f'  ok       {fn}: {old[:60]!r}')
    open(path, 'w', encoding='utf-8').write(s)

# 1. TFT object becomes the localised subclass ------------------------------------------------
for f in ['Touchscreen.cpp', 'ducky.cpp', 'bleconfig.h', 'config.h', 'subconfig.h', 'utils.h', 'wificonfig.h']:
    edit(f, [('extern TFT_eSPI tft;', INC + 'extern TftCn tft;', 1)])
edit('ESP32-DIV.ino', [
    ('TFT_eSPI tft = TFT_eSPI();', 'TftCn tft;  // zh-CN: localised TFT_eSPI (was: TFT_eSPI tft = TFT_eSPI();)', 1),
    ('  Serial.println("[boot] start");\n', '  Serial.println("[boot] start");\n  i18n::begin();  // zh-CN: load saved UI language\n  currentBatteryVoltage = readBatteryVoltage();  // zh-CN: moved here from the static initializer above\n', 1),
    # FPU (and ADC) use in a C++ static initializer runs before the FreeRTOS scheduler: IDF treats a
    # coprocessor exception outside a thread as fatal (xtensa_vectors.S, .L_xt_coproc_invalid)
    ('float currentBatteryVoltage = readBatteryVoltage();',
     'float currentBatteryVoltage = 0.0f;  // zh-CN: was readBatteryVoltage(); FPU/ADC must not run in a static initializer (scheduler not started), assigned at the top of setup()', 1),
])

# 2. text that is wrapped / truncated by upstream helpers must be translated *before* it is measured -
edit('utils.cpp', [
    ('String msgProbe = message ? String(message) : String("");', 'String msgProbe = i18n::tr(message ? message : "");' + Z, 1),
    ('String msg = message ? String(message) : String("");', 'String msg = i18n::tr(message ? message : "");' + Z, 1),
    ('void printWrappedText(int x, int y, int maxWidth, const char* text) {\n    String message = text;',
     'void printWrappedText(int x, int y, int maxWidth, const char* text) {\n    String message = i18n::tr(text);' + Z, 1),
])
edit('rfid.cpp', [
    ('  String message = text ? text : "";', '  String message = i18n::tr(text ? text : "");' + Z, 3),
    ('  String remaining = text;', '  String remaining = i18n::tr(text.c_str());' + Z, 1),
    ('  String t = title;\n  const int maxW', '  String t = i18n::tr(title);' + Z + '\n  const int maxW', 1),
    ('    String t = title;\n    const bool needsEllipsis', '    String t = i18n::tr(title);' + Z + '\n    const bool needsEllipsis', 1),
    ('static String rfidFitStatusText(const String& text) {', 'static String rfidFitStatusText(const String& text_) {\n  const String text = i18n::tr(text_.c_str());' + Z, 1),
    ('static String rfidFitLogText(const String& text) {', 'static String rfidFitLogText(const String& text_) {\n  const String text = i18n::tr(text_.c_str());' + Z, 1),
])
edit('gps.cpp', [
    ('  String message = text ? text : "";', '  String message = i18n::tr(text ? text : "");' + Z, 1),
    ('  String t = text ? text : "";\n  if (maxW <= 0)', '  String t = i18n::tr(text ? text : "");' + Z + '\n  if (maxW <= 0)', 1),
])
edit('bluetooth.cpp', [
    ('static String spooferFitText(const char* text, int maxWidth) {\n  String out = text;', 'static String spooferFitText(const char* text, int maxWidth) {\n  String out = i18n::tr(text);' + Z, 1),
    ('static String scannerFitStatusText(const String& text) {', 'static String scannerFitStatusText(const String& text_) {\n  const String text = i18n::tr(text_.c_str());' + Z, 1),
])
edit('ir.cpp', [
    ('static String irFitStatusText(const String& text) {', 'static String irFitStatusText(const String& text_) {\n  const String text = i18n::tr(text_.c_str());' + Z, 1),
    ('static String truncateWithEllipsis(const String& s, int maxPx) {', 'static String truncateWithEllipsis(const String& s_, int maxPx) {\n  const String s = i18n::tr(s_.c_str());' + Z, 1),
])
edit('ducky.cpp', [
    ('static String fitText(const String& s, int pixWidth, int font = 2) {', 'static String fitText(const String& s_, int pixWidth, int font = 2) {\n  const String s = i18n::tr(s_.c_str());' + Z, 1),
])

# 3. Settings -> Language row -----------------------------------------------------------------
edit('utils.cpp', [
 ('static const char* items[] = {"Brightness", "Theme", "Accent", "NeoPixel", "Auto Scan"};',
  'static const char* items[] = {"Brightness", "Theme", "Accent", "NeoPixel", "Auto Scan", "Language"};  // zh-CN: +Language', 1),
 ('static bool     last_autoScan;\n', 'static bool     last_autoScan;\nstatic i18n::Lang last_lang;  // zh-CN\n', 1),
 ('static Rect backRect(){', WIDGET + 'static Rect backRect(){', 1),
 ('  drawAutoScan(autoScan, sel==4);\n\n  drawFooter(false, false);',
  '  drawAutoScan(autoScan, sel==4);\n  drawLanguage(i18n::lang(), sel==5);  // zh-CN\n\n  drawFooter(false, false);', 1),
 ('  last_autoScan     = autoScan;\n  uiDirty = false;\n}', '  last_autoScan     = autoScan;\n  last_lang         = i18n::lang();  // zh-CN\n  uiDirty = false;\n}', 1),
 ('  if (s.theme != last_theme || s.accentColor != last_accent) {',
  '  if (i18n::lang() != last_lang) {  // zh-CN: language switched -> repaint everything\n    drawAll();\n    return;\n  }\n\n  if (s.theme != last_theme || s.accentColor != last_accent) {', 1),
 ('    drawCardStatic(4, sel==4);  drawSwitchWidgetRow(autoScan, sel==4, 4);\n    last_sel = sel;',
  '    drawCardStatic(4, sel==4);  drawSwitchWidgetRow(autoScan, sel==4, 4);\n    drawCardStatic(5, sel==5);  drawLangWidget(i18n::lang(), sel==5);  // zh-CN\n    last_sel = sel;', 1),
 ('static void handleTouch() {', """static bool applyLanguage(i18n::Lang l) {  // zh-CN
  if (i18n::lang() == l) return false;
  i18n::setLang(l);            // persisted in NVS, independent of the SD card
  uiDirty = true;
  lastChangeMs = millis();
  return true;
}

static void handleTouch() {""", 1),
 ('  } else if (sel == 4) {\n    Rect tr = rSwitchTrack(4);', """  } else if (sel == 5) {  // zh-CN: language
    Rect e = rLangEn(), z = rLangZh();
    uint32_t now = millis();
    if (now - lastToggleMs > 300) {
      if (tx >= e.x && tx <= e.x+e.w && ty >= e.y && ty <= e.y+e.h) { if (applyLanguage(i18n::LANG_EN)) lastToggleMs = now; }
      else if (tx >= z.x && tx <= z.x+z.w && ty >= z.y && ty <= z.y+z.h) { if (applyLanguage(i18n::LANG_ZH)) lastToggleMs = now; }
    }
  } else if (sel == 4) {
    Rect tr = rSwitchTrack(4);""", 1),
 ('    else if (sel==4)                   { applyAutoScan(false); }', '    else if (sel==4)                   { applyAutoScan(false); }\n    else if (sel==5)                   { applyLanguage(i18n::LANG_EN); }', 1),
 ('    else if (sel==4)                   { applyAutoScan(true); }', '    else if (sel==4)                   { applyAutoScan(true); }\n    else if (sel==5)                   { applyLanguage(i18n::LANG_ZH); }', 1),
])

# 4. partition table identical to the official binary ------------------------------------------
part = os.path.join(SK, 'partitions.csv')
if not os.path.exists(part):
    open(part, 'w').write("""# Name,   Type, SubType, Offset,   Size,     Flags
nvs,      data, nvs,     0x9000,   0x5000,
otadata,  data, ota,     0xe000,   0x2000,
app0,     app,  ota_0,   0x10000,  0x1e0000,
app1,     app,  ota_1,   0x1f0000, 0x1e0000,
spiffs,   data, spiffs,  0x3d0000, 0x20000,
coredump, data, coredump,0x3f0000, 0x10000,
""")
    print('  ok       partitions.csv created')
print('done. Next: copy ESP32-DIV/src/zh_cn/ into the sketch (if not present) and run zh_cn/tools/build.sh')
