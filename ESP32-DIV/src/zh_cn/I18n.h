// ESP32-DIV zh-CN localisation layer: language state + run-time dictionary.
// Self-contained: upstream code only needs  i18n::begin()  and the TftCn display class.
#pragma once
#include <Arduino.h>

#ifndef ZH_DEFAULT_LANG
#define ZH_DEFAULT_LANG 1          // 0 = English, 1 = Simplified Chinese
#endif

namespace i18n {

enum Lang : uint8_t { LANG_EN = 0, LANG_ZH = 1 };

void  begin();                     // load saved language (NVS) - call once at boot
Lang  lang();
bool  isZh();
void  setLang(Lang l, bool persist = true);

// Translate an English UI string. Returns the Chinese text (flash or a static scratch
// buffer valid until the next call) or nullptr when there is no entry / language is EN.
const char* translate(const char* en);
// Convenience: translated text or the original.
inline const char* tr(const char* en) { if (!en) return ""; const char* t = translate(en); return t ? t : en; }

// ---- glyph access (used by TftCn) ----
struct Glyph { const uint8_t* rows; bool half; };
bool glyphFor(uint16_t cp, uint8_t px, Glyph& out);   // px = 10 or 12

}  // namespace i18n
