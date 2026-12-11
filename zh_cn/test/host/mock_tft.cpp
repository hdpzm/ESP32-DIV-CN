// Host-side TFT_eSPI mock implementation (testing only). Stock fonts come from the real library sources.
#include <TFT_eSPI.h>
#include "../../../../zh_cn/test/host/fonts_include.h"
#include <algorithm>

TFT_eSPI::TFT_eSPI(int16_t w, int16_t h) : _w(w), _h(h) { fb.assign((size_t)w * h, 0); }
void TFT_eSPI::drawPixel(int32_t x, int32_t y, uint32_t c) { if (x >= 0 && y >= 0 && x < _w && y < _h) fb[y * _w + x] = (uint16_t)c; }
void TFT_eSPI::fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c) {
  for (int32_t j = y; j < y + h; j++) for (int32_t i = x; i < x + w; i++) drawPixel(i, j, c);
}
void TFT_eSPI::drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) { drawPixel(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
}
void TFT_eSPI::fillRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    int cx = i < r ? r - i - 1 : (i >= w - r ? i - (w - r) : -1), cy = j < r ? r - j - 1 : (j >= h - r ? j - (h - r) : -1);
    if (cx >= 0 && cy >= 0 && cx * cx + cy * cy > r * r) continue;
    drawPixel(x + i, y + j, c);
  }
}
void TFT_eSPI::drawRoundRect(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t c) {
  drawFastHLine(x + r, y, w - 2 * r, c); drawFastHLine(x + r, y + h - 1, w - 2 * r, c);
  drawFastVLine(x, y + r, h - 2 * r, c); drawFastVLine(x + w - 1, y + r, h - 2 * r, c);
}
void TFT_eSPI::drawBitmap(int16_t x, int16_t y, const uint8_t* b, int16_t w, int16_t h, uint16_t fg) {
  int bw = (w + 7) / 8;
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (b[j * bw + i / 8] & (0x80 >> (i & 7))) drawPixel(x + i, y + j, fg);
}
int16_t TFT_eSPI::fontHeight(uint8_t font) { return (font == 2 ? 16 : 8) * textsize; }
int16_t TFT_eSPI::textWidth(const char* s, uint8_t font) {
  int w = 0;
  if (font == 2) { for (; *s; s++) { uint8_t c = (uint8_t)*s; w += widtbl_f16[(c > 31 && c < 128 ? c : 32) - 32]; } return w * textsize; }
  int n = 0; for (; *s; s++) if (((uint8_t)*s & 0xC0) != 0x80) n++;
  return n * 6 * textsize;
}
int16_t TFT_eSPI::drawChar(uint16_t c, int32_t x, int32_t y, uint8_t font) {
  bool fill = textcolor != textbgcolor;
  if (font == 2) {
    if (c < 32 || c > 127) return 0;
    int width = widtbl_f16[c - 32]; const uint8_t* p = chrtbl_f16[c - 32];
    int wb = (width + 6) / 8;
    for (int i = 0; i < 16; i++) {
      if (fill) fillRect(x, y + i * textsize, width * textsize, textsize, textbgcolor);
      for (int k = 0; k < wb; k++) { uint8_t line = p[wb * i + k];
        for (int b = 0; b < 8; b++) if (line & (0x80 >> b)) fillRect(x + (k * 8 + b) * textsize, y + i * textsize, textsize, textsize, textcolor); }
    }
    return width * textsize;
  }
  if (c > 255) return 0;
  if (c > 175) c++;
  for (int i = 0; i < 6; i++) {
    uint8_t line = (i == 5) ? 0 : glcd_font[c * 5 + i];
    for (int j = 0; j < 8; j++) {
      if (line & 1) fillRect(x + i * textsize, y + j * textsize, textsize, textsize, textcolor);
      else if (fill) fillRect(x + i * textsize, y + j * textsize, textsize, textsize, textbgcolor);
      line >>= 1;
    }
  }
  return 6 * textsize;
}
int16_t TFT_eSPI::drawString(const char* s, int32_t x, int32_t y, uint8_t font) {
  int cw = textWidth(s, font), ch = (font == 1) ? 8 * textsize : fontHeight(font);
  int base = (font == 2) ? 13 * textsize : 0;
  switch (textdatum) {
    case TC_DATUM: x -= cw / 2; break; case TR_DATUM: x -= cw; break;
    case ML_DATUM: y -= ch / 2; break; case MC_DATUM: x -= cw / 2; y -= ch / 2; break; case MR_DATUM: x -= cw; y -= ch / 2; break;
    case BL_DATUM: y -= ch; break; case BC_DATUM: x -= cw / 2; y -= ch; break; case BR_DATUM: x -= cw; y -= ch; break;
    case L_BASELINE: y -= base; break; case C_BASELINE: x -= cw / 2; y -= base; break; case R_BASELINE: x -= cw; y -= base; break;
  }
  int sum = 0;
  for (; *s; s++) sum += drawChar((uint8_t)*s, x + sum, y, font);
  if (padX > cw && textcolor != textbgcolor) {
    int px = x + cw;
    switch (textdatum % 3) { case 0: fillRect(px, y, padX - cw, ch, textbgcolor); break;
      case 1: fillRect(px, y, (padX - cw) >> 1, ch, textbgcolor); fillRect(x - ((padX - cw) >> 1), y, (padX - cw) >> 1, ch, textbgcolor); break;
      case 2: fillRect(x - (padX - cw), y, padX - cw, ch, textbgcolor); break; }
  }
  return sum;
}
size_t TFT_eSPI::write(uint8_t c) {
  int h = (textfont == 1) ? 8 * textsize : fontHeight(textfont);
  if (c == '\r') return 1;
  if (c == '\n') { cursor_x = 0; cursor_y += h; return 1; }
  uint8_t ch = c;
  int w = (textfont == 2) ? (ch > 31 && ch < 128 ? widtbl_f16[ch - 32] : 0) * textsize : 6 * textsize;
  if (textwrapX && cursor_x + w > _w) { cursor_x = 0; cursor_y += h; }
  cursor_x += drawChar(ch, cursor_x, cursor_y, textfont);
  return 1;
}
void TFT_eSPI::savePPM(const char* path, int scale) {
  FILE* f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", _w * scale, _h * scale);
  for (int y = 0; y < _h * scale; y++) for (int x = 0; x < _w * scale; x++) {
    uint16_t c = fb[(y / scale) * _w + x / scale];
    uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}
