// Resource tables produced by zh_cn/tools/gen_i18n.py (see zh_data.cpp).
#pragma once
#include <stdint.h>
namespace zhdata {
extern const uint16_t kDictCount;
extern const uint32_t kDictHash[];   // FNV-1a(English), ascending
extern const uint16_t kDictOff[];    // offset of the Chinese string inside kPool
extern const uint16_t kPatCount;     // printf-style patterns ("Page %d/%d")
extern const uint16_t kPatEn[];
extern const uint16_t kPatZh[];
extern const char     kPool[];
extern const uint16_t kGlyphCount;
extern const uint16_t kGlyphCp[];    // ascending Unicode code points
extern const uint8_t  kGlyphHalf[];  // 1 = half-width advance
extern const uint8_t  kGlyph12[];    // 12 rows x 2 bytes per glyph, MSB = left pixel
extern const uint8_t  kGlyph10[];    // 10 rows x 2 bytes per glyph
}
