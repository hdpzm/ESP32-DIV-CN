// Host-side mock of TFT_eSPI (framebuffer + the stock font 1 / font 2 renderers) for layout tests.
#pragma once
#include <Arduino.h>
#include <vector>
#define TFT_WIDTH 240
#define TFT_HEIGHT 320
#define TL_DATUM 0
#define TC_DATUM 1
#define TR_DATUM 2
#define ML_DATUM 3
#define CL_DATUM 3
#define MC_DATUM 4
#define CC_DATUM 4
#define MR_DATUM 5
#define CR_DATUM 5
#define BL_DATUM 6
#define BC_DATUM 7
#define BR_DATUM 8
#define L_BASELINE 9
#define C_BASELINE 10
#define R_BASELINE 11

class TFT_eSPI : public Print {
 public:
  TFT_eSPI(int16_t w = TFT_WIDTH, int16_t h = TFT_HEIGHT);
  int16_t width() { return _w; }
  int16_t height() { return _h; }
  std::vector<uint16_t> fb;
  // state (public like the real library)
  uint32_t textcolor = 0xFFFF, textbgcolor = 0xFFFF;
  uint8_t textfont = 1, textsize = 1, textdatum = 0;
  int32_t cursor_x = 0, cursor_y = 0, padX = 0;
  bool textwrapX = true, textwrapY = false;
  void setCursor(int16_t x, int16_t y) { cursor_x = x; cursor_y = y; }
  void setTextColor(uint16_t c) { textcolor = textbgcolor = c; }
  void setTextColor(uint16_t c, uint16_t b) { textcolor = c; textbgcolor = b; }
  void setTextFont(uint8_t f) { textfont = f; }
  void setTextSize(uint8_t s) { textsize = s ? s : 1; }
  void setTextDatum(uint8_t d) { textdatum = d; }
  void setTextPadding(uint16_t p) { padX = p; }
  void setTextWrap(bool x, bool y = false) { textwrapX = x; textwrapY = y; }
  // drawing
  void drawPixel(int32_t x, int32_t y, uint32_t c);
  void fillScreen(uint32_t c) { fillRect(0, 0, _w, _h, c); }
  void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c);
  void drawFastHLine(int32_t x, int32_t y, int32_t w, uint32_t c) { fillRect(x, y, w, 1, c); }
  void drawFastVLine(int32_t x, int32_t y, int32_t h, uint32_t c) { fillRect(x, y, 1, h, c); }
  void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) { drawFastHLine(x, y, w, c); drawFastHLine(x, y + h - 1, w, c); drawFastVLine(x, y, h, c); drawFastVLine(x + w - 1, y, h, c); }
  void fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c);
  void drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c);
  void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c);
  void drawBitmap(int16_t x, int16_t y, const uint8_t* bmp, int16_t w, int16_t h, uint16_t fg);
  // text
  int16_t fontHeight(uint8_t font);
  int16_t fontHeight() { return fontHeight(textfont); }
  int16_t textWidth(const char* s, uint8_t font);
  int16_t textWidth(const char* s) { return textWidth(s, textfont); }
  int16_t drawString(const char* s, int32_t x, int32_t y, uint8_t font);
  int16_t drawString(const char* s, int32_t x, int32_t y) { return drawString(s, x, y, textfont); }
  int16_t drawChar(uint16_t c, int32_t x, int32_t y, uint8_t font);
  virtual size_t write(uint8_t c) override;
  // helpers for the harness
  void savePPM(const char* path, int scale = 2);
 private:
  int16_t _w, _h;
};
