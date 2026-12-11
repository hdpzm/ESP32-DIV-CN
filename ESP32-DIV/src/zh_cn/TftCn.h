// TftCn - drop-in replacement for TFT_eSPI that
//   * translates English UI strings at draw time (see I18n.h), and
//   * draws CJK / non-ASCII characters from the built-in 10 px / 12 px bitmap font.
// ASCII text still goes through the stock TFT_eSPI fonts, so with English selected the
// output is identical to the upstream firmware.
#pragma once
#include <TFT_eSPI.h>
#include "I18n.h"

class TftCn : public TFT_eSPI {
 public:
  TftCn(int16_t w = TFT_WIDTH, int16_t h = TFT_HEIGHT) : TFT_eSPI(w, h) {}

  // print()/println()/printf() all end up here
  using TFT_eSPI::write;
  size_t write(const uint8_t* buf, size_t len) override;

  int16_t drawString(const char* s, int32_t x, int32_t y, uint8_t font);
  int16_t drawString(const char* s, int32_t x, int32_t y) { return drawString(s, x, y, textfont); }
  int16_t drawString(const String& s, int32_t x, int32_t y, uint8_t font) { return drawString(s.c_str(), x, y, font); }
  int16_t drawString(const String& s, int32_t x, int32_t y) { return drawString(s.c_str(), x, y, textfont); }

  int16_t drawCentreString(const char* s, int32_t x, int32_t y, uint8_t font);
  int16_t drawRightString(const char* s, int32_t x, int32_t y, uint8_t font);
  int16_t drawCentreString(const String& s, int32_t x, int32_t y, uint8_t font) { return drawCentreString(s.c_str(), x, y, font); }
  int16_t drawRightString(const String& s, int32_t x, int32_t y, uint8_t font) { return drawRightString(s.c_str(), x, y, font); }

  int16_t textWidth(const char* s, uint8_t font);
  int16_t textWidth(const char* s) { return textWidth(s, textfont); }
  int16_t textWidth(const String& s, uint8_t font) { return textWidth(s.c_str(), font); }
  int16_t textWidth(const String& s) { return textWidth(s.c_str(), textfont); }

 private:
  int16_t drawStr(const char* s, int32_t x, int32_t y, uint8_t font, uint8_t datum);
  int16_t measure(const char* s, uint8_t font);
  int16_t drawGlyphCell(uint16_t cp, int32_t x, int32_t y, uint8_t font, bool fillBg);
  int16_t glyphAdvance(uint16_t cp, uint8_t font);
  uint8_t glyphPx(uint8_t font);
};
