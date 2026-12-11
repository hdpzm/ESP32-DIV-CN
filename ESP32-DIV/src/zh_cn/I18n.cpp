#include "I18n.h"
#include "zh_data.h"
#include <Preferences.h>
#include <string.h>

namespace i18n {

static Lang s_lang = (Lang)ZH_DEFAULT_LANG;
static char s_buf[768];            // scratch for pattern / prefix results

static const char* const NVS_NS = "esp32div";
static const char* const NVS_KEY = "lang";

void begin() {
  Preferences p;
  if (p.begin(NVS_NS, true)) {
    s_lang = (Lang)p.getUChar(NVS_KEY, (uint8_t)ZH_DEFAULT_LANG);
    p.end();
  }
  if (s_lang > LANG_ZH) s_lang = LANG_ZH;
}

Lang lang() { return s_lang; }
bool isZh() { return s_lang == LANG_ZH; }

void setLang(Lang l, bool persist) {
  s_lang = l;
  if (!persist) return;
  Preferences p;
  if (p.begin(NVS_NS, false)) { p.putUChar(NVS_KEY, (uint8_t)l); p.end(); }
}

// ------------------------------------------------------------------ lookup
static inline uint32_t fnv(const char* s, size_t n) {
  uint32_t h = 0x811C9DC5u;
  while (n--) { h ^= (uint8_t)*s++; h *= 0x01000193u; }
  return h;
}

static const char* dictFind(const char* s, size_t n) {
  const uint32_t h = fnv(s, n);
  int lo = 0, hi = (int)zhdata::kDictCount - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint32_t v = zhdata::kDictHash[mid];
    if (v == h) return zhdata::kPool + zhdata::kDictOff[mid];
    if (v < h) lo = mid + 1; else hi = mid - 1;
  }
  return nullptr;
}

static inline bool isSpecEnd(char c) { return strchr("diouxXeEfgGcs", c) != nullptr; }

// parse one printf spec starting at p[0]=='%'; returns pointer after it, sets *conv. "%%" -> conv='%'
static const char* parseSpec(const char* p, char* conv) {
  const char* q = p + 1;
  if (*q == '%') { *conv = '%'; return q + 1; }
  while (*q && strchr("-+ 0#", *q)) q++;
  while (*q >= '0' && *q <= '9') q++;
  if (*q == '.') { q++; while (*q >= '0' && *q <= '9') q++; }
  while (*q && strchr("hlzjt", *q)) q++;
  if (!*q || !isSpecEnd(*q)) return nullptr;
  *conv = *q;
  return q + 1;
}

static const int kMaxCaps = 40;   // longest real template has 24 placeholders (RFID hex dumps); keep >50% headroom
struct Cap { const char* p; size_t n; };

// Match runtime string s against English pattern pat. Fills caps. false if no match.
static bool patMatch(const char* pat, const char* s, Cap* caps, int& ncap) {
  ncap = 0;
  while (*pat) {
    if (*pat == '%') {
      char conv;
      const char* after = parseSpec(pat, &conv);
      if (!after) return false;
      if (conv == '%') { if (*s != '%') return false; s++; pat = after; continue; }
      if (ncap >= kMaxCaps) return false;
      if (conv == 'c') { if (!*s) return false; caps[ncap++] = {s, 1}; s++; pat = after; continue; }
      // literal text that follows the spec ("%%" collapses to '%')
      char lit[48]; size_t ll = 0; const char* q = after;
      while (*q && ll < sizeof(lit) - 1) {
        if (*q == '%') { if (q[1] == '%') { lit[ll++] = '%'; q += 2; continue; } break; }
        lit[ll++] = *q++;
      }
      lit[ll] = 0;
      const char* end;
      if (ll == 0) {
        if (*q) {                                                 // adjacent specs: only "%d%s"-style (numeric first)
          if (!strchr("diuxXo", conv)) return false;
          end = s; while (*end && strchr("+-0123456789 ", *end)) end++;
          if (end == s) return false;
        } else end = s + strlen(s);
      } else {
        end = strstr(s, lit);
        if (!end) return false;
      }
      caps[ncap++] = {s, (size_t)(end - s)};
      s = end; pat = after;
    } else {
      if (*s != *pat) return false;
      s++; pat++;
    }
  }
  return *s == 0;
}

static const char* patRender(const char* zh, const Cap* caps, int ncap) {
  size_t o = 0; int ci = 0;
  while (*zh && o + 1 < sizeof(s_buf)) {
    if (*zh == '%') {
      char conv; const char* after = parseSpec(zh, &conv);
      if (!after) { s_buf[o++] = *zh++; continue; }
      if (conv == '%') { s_buf[o++] = '%'; zh = after; continue; }
      if (ci < ncap) {
        const char* cp = caps[ci].p; size_t n = caps[ci].n;
        if (const char* z = dictFind(cp, n)) { cp = z; n = strlen(z); }   // captured text may itself be a known string
        if (o + n + 1 >= sizeof(s_buf)) n = sizeof(s_buf) - 1 - o;
        memcpy(s_buf + o, cp, n); o += n; ci++;
      }
      zh = after;
    } else s_buf[o++] = *zh++;
  }
  s_buf[o] = 0;
  return s_buf;
}

static const char* joinPrefix(const char* zh, const char* rest, size_t restLen) {
  size_t zl = strlen(zh);
  if (zl + restLen + 1 > sizeof(s_buf)) return nullptr;
  memcpy(s_buf, zh, zl); memcpy(s_buf + zl, rest, restLen); s_buf[zl + restLen] = 0;
  return s_buf;
}

const char* translate(const char* s) {
  if (s_lang != LANG_ZH || !s || !*s) return nullptr;
  if ((uint8_t)s[0] >= 0x80) return nullptr;                      // already localised / user data
  bool alpha = false; size_t n = 0;
  for (const char* p = s; *p; p++, n++) { char c = *p; if ((c | 0x20) >= 'a' && (c | 0x20) <= 'z') alpha = true; }
  if (!alpha) return nullptr;

  if (const char* z = dictFind(s, n)) return z;

  // printf style patterns
  if (zhdata::kPatCount) {
    Cap caps[kMaxCaps]; int nc;
    for (uint16_t i = 0; i < zhdata::kPatCount; i++) {
      const char* pat = zhdata::kPool + zhdata::kPatEn[i];
      if (*pat != '%' && *pat != *s) continue;
      if (patMatch(pat, s, caps, nc)) return patRender(zhdata::kPool + zhdata::kPatZh[i], caps, nc);
    }
  }

  // "Label: dynamic value"  ->  translated label + untouched rest
  for (size_t i = 0; i < n && i < 40; i++) {
    if (s[i] != ':') continue;
    size_t j = i + 1;
    for (int k = 0; k < 2; k++) {                                 // "Label:" and "Label: "
      size_t len = j + k;
      if (len > n) break;
      if (k == 1 && s[j] != ' ') break;
      if (const char* z = dictFind(s, len)) return joinPrefix(z, s + len, n - len);
    }
  }
  // "Found 12"  ->  key "Found " + number tail;   "5 channel(s)" -> number + key " channel(s)"
  {
    size_t d = 0;
    while (d < n && !(s[d] >= '0' && s[d] <= '9')) d++;
    if (d > 0 && d < n && (s[d - 1] == ' ')) {
      if (const char* z = dictFind(s, d)) return joinPrefix(z, s + d, n - d);
    }
    size_t e = 0;
    while (e < n && ((s[e] >= '0' && s[e] <= '9') || s[e] == '.' || s[e] == '-' )) e++;
    if (e > 0 && e < n) {
      if (const char* z = dictFind(s + e, n - e)) {
        size_t zl = strlen(z);
        if (e + zl + 1 > sizeof(s_buf)) return nullptr;
        memcpy(s_buf, s, e); memcpy(s_buf + e, z, zl); s_buf[e + zl] = 0;
        return s_buf;
      }
    }
  }
  return nullptr;
}

// ------------------------------------------------------------------ glyphs
bool glyphFor(uint16_t cp, uint8_t px, Glyph& out) {
  int lo = 0, hi = (int)zhdata::kGlyphCount - 1;
  while (lo <= hi) {
    int mid = (lo + hi) >> 1;
    uint16_t v = zhdata::kGlyphCp[mid];
    if (v == cp) {
      out.rows = (px >= 12) ? zhdata::kGlyph12 + (size_t)mid * 24 : zhdata::kGlyph10 + (size_t)mid * 20;
      out.half = zhdata::kGlyphHalf[mid] != 0;
      return true;
    }
    if (v < cp) lo = mid + 1; else hi = mid - 1;
  }
  return false;
}

}  // namespace i18n
