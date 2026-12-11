#include "TftCn.h"

// ---------------------------------------------------------------- helpers
static inline bool hasNonAscii(const char* s) {
  for (; *s; s++) if ((uint8_t)*s >= 0x80) return true;
  return false;
}

// Decode one UTF-8 sequence; returns bytes consumed (>=1).  cp == 0 means "invalid / truncated: draw nothing"
// (strings cut at a byte boundary by upstream truncation code simply lose the half character).
static size_t utf8Next(const uint8_t* p, size_t left, uint16_t& cp) {
  uint8_t c = p[0];
  if (c < 0x80) { cp = c; return 1; }
  cp = 0;
  if ((c & 0xE0) == 0xC0) {
    if (left >= 2 && (p[1] & 0xC0) == 0x80) { cp = ((c & 0x1F) << 6) | (p[1] & 0x3F); return 2; }
    return left >= 2 ? 1 : left;
  }
  if ((c & 0xF0) == 0xE0) {
    if (left >= 3 && (p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
      cp = ((c & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F); return 3;
    }
    return left >= 3 ? 1 : left;
  }
  if ((c & 0xF8) == 0xF0) { cp = 0xFFFD; return left >= 4 ? 4 : left; }   // astral plane (emoji): shown as '?'
  return 1;                                                                // stray continuation byte
}

uint8_t TftCn::glyphPx(uint8_t font) {
  // text cell height of the active ASCII font -> choose the nearest bitmap font
  int h = (font == 1) ? 8 * textsize : fontHeight(font);
  return (h <= 11) ? 10 : 12;
}

int16_t TftCn::glyphAdvance(uint16_t cp, uint8_t font) {
  uint8_t px = glyphPx(font);
  i18n::Glyph g;
  if (!i18n::glyphFor(cp, px, g)) return px;                  // unknown char -> blank cell
  return g.half ? px / 2 : px;
}

// Draw one glyph with its cell box at (x,y) where the box height equals the ASCII font height.
int16_t TftCn::drawGlyphCell(uint16_t cp, int32_t x, int32_t y, uint8_t font, bool fillBg) {
  const uint8_t px = glyphPx(font);
  const int h = (font == 1) ? 8 * textsize : fontHeight(font);
  i18n::Glyph g;
  bool have = i18n::glyphFor(cp, px, g);
  if (!have) i18n::glyphFor('?', px, g), have = true;
  const int adv = glyphAdvance(cp, font);
  if (fillBg) fillRect(x, y, adv, h, textbgcolor);
  const int yo = y + (h - px) / 2;                           // centre the bitmap inside the text line
  for (int r = 0; r < px; r++) {
    uint16_t bits = ((uint16_t)g.rows[r * 2] << 8) | g.rows[r * 2 + 1];   // MSB = left
    int c = 0;
    while (c < px) {
      if (!(bits & (0x8000 >> c))) { c++; continue; }
      int s = c;
      while (c < px && (bits & (0x8000 >> c))) c++;
      drawFastHLine(x + s, yo + r, c - s, textcolor);
    }
  }
  return adv;
}

// ---------------------------------------------------------------- measuring
int16_t TftCn::measure(const char* s, uint8_t font) {
  if (!hasNonAscii(s)) return TFT_eSPI::textWidth(s, font);
  const uint8_t* p = (const uint8_t*)s;
  size_t left = strlen(s);
  int total = 0;
  char tmp[2] = {0, 0};
  while (left) {
    uint16_t cp;
    size_t n = utf8Next(p, left, cp);
    if (cp == 0) {}
    else if (cp < 0x80) { tmp[0] = (char)cp; total += TFT_eSPI::textWidth(tmp, font); }
    else total += glyphAdvance(cp, font);
    p += n; left -= n;
  }
  return total;
}

int16_t TftCn::textWidth(const char* s, uint8_t font) {
  if (!s) return 0;
  const char* z = i18n::translate(s);
  return measure(z ? z : s, font);
}

// ---------------------------------------------------------------- drawing
int16_t TftCn::drawStr(const char* s, int32_t x, int32_t y, uint8_t font, uint8_t datum) {
  const uint8_t saveDatum = textdatum;
  int16_t ret;
  if (!hasNonAscii(s)) {                         // pure ASCII: stock renderer (identical to upstream)
    textdatum = datum;
    ret = TFT_eSPI::drawString(s, x, y, font);
    textdatum = saveDatum;
    return ret;
  }
  const int cw = measure(s, font);
  const int h = (font == 1) ? 8 * textsize : fontHeight(font);
  const uint8_t col = datum % 3;                 // 0 left,1 centre,2 right
  const uint8_t row = (datum / 3);               // 0 top,1 middle,2 bottom (>=3: baseline -> bottom)
  int x0 = x, y0 = y;
  if (datum < 9) {
    if (col == 1) x0 -= cw / 2; else if (col == 2) x0 -= cw;
    if (row == 1) y0 -= h / 2; else if (row == 2) y0 -= h;
  } else {                                       // baseline datums
    if (col == 1) x0 -= cw / 2; else if (col == 2) x0 -= cw;
    y0 -= h * 4 / 5;
  }
  const bool opaque = (textcolor != textbgcolor);
  const int32_t savePad = padX;
  padX = 0;                                      // padding is applied once, below
  textdatum = TL_DATUM;
  const uint8_t* p = (const uint8_t*)s;
  size_t left = strlen(s);
  int cx = x0;
  char run[64];
  while (left) {
    uint16_t cp;
    size_t n = utf8Next(p, left, cp);
    if (cp == 0) { p += n; left -= n; continue; }
    if (cp < 0x80) {                              // gather an ASCII run
      size_t rl = 0; const uint8_t* q = p; size_t ql = left;
      while (ql && *q < 0x80 && rl < sizeof(run) - 1) { run[rl++] = (char)*q++; ql--; }
      run[rl] = 0;
      cx += TFT_eSPI::drawString(run, cx, y0, font);
      p = q; left = ql;
    } else {
      cx += drawGlyphCell(cp, cx, y0, font, opaque);
      p += n; left -= n;
    }
  }
  padX = savePad;
  if (padX > cw && opaque) {                     // honour setTextPadding()
    int pad = padX - cw;
    if (col == 0) fillRect(x0 + cw, y0, pad, h, textbgcolor);
    else if (col == 1) { fillRect(x0 + cw, y0, pad >> 1, h, textbgcolor); fillRect(x0 - (pad >> 1), y0, pad >> 1, h, textbgcolor); }
    else fillRect(x0 - pad, y0, pad, h, textbgcolor);
  }
  textdatum = saveDatum;
  return cx - x0;
}

int16_t TftCn::drawString(const char* s, int32_t x, int32_t y, uint8_t font) {
  if (!s) return 0;
  const char* z = i18n::translate(s);
  return drawStr(z ? z : s, x, y, font, textdatum);
}
int16_t TftCn::drawCentreString(const char* s, int32_t x, int32_t y, uint8_t font) {
  if (!s) return 0;
  const char* z = i18n::translate(s);
  return drawStr(z ? z : s, x, y, font, TC_DATUM);
}
int16_t TftCn::drawRightString(const char* s, int32_t x, int32_t y, uint8_t font) {
  if (!s) return 0;
  const char* z = i18n::translate(s);
  return drawStr(z ? z : s, x, y, font, TR_DATUM);
}

// print()/println()/printf(): called by Print with arbitrary byte chunks
size_t TftCn::write(const uint8_t* buf, size_t len) {
  if (!buf || !len) return 0;
  static char in[400];
  const char* text = nullptr;
  if (len < sizeof(in) && i18n::isZh()) {
    memcpy(in, buf, len); in[len] = 0;
    text = i18n::translate(in);
  }
  const uint8_t* p; size_t left;
  if (text) { p = (const uint8_t*)text; left = strlen(text); } else { p = buf; left = len; }

  bool nonAscii = false;
  for (size_t i = 0; i < left; i++) if (p[i] >= 0x80) { nonAscii = true; break; }
  if (!nonAscii) { Print::write(p, left); return len; }        // stock path: Print -> TFT_eSPI::write(uint8_t)

  const bool opaque = (textcolor != textbgcolor);
  const uint8_t font = textfont;
  const int h = (font == 1) ? 8 * textsize : fontHeight(font);
  while (left) {
    uint16_t cp;
    size_t n = utf8Next(p, left, cp);
    if (cp == 0) { p += n; left -= n; continue; }
    if (cp < 0x80) {
      size_t rl = 1;
      while (rl < left && p[rl] < 0x80) rl++;
      Print::write(p, rl);                          // newline / wrap handled by TFT_eSPI
      n = rl;
    } else {
      int adv = glyphAdvance(cp, font);
      if (textwrapX && cursor_x + adv > width()) { cursor_y += h; cursor_x = 0; }
      cursor_x += drawGlyphCell(cp, cursor_x, cursor_y, font, opaque);
    }
    p += n; left -= n;
  }
  return len;
}
