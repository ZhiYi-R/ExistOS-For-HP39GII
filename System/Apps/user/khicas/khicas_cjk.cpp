/**
 * @file System/Apps/user/khicas/khicas_cjk.cpp
 * @brief C-callable CJK glyph lookup wrapper for KhiCAS.
 */
#include "khicas_cjk.h"

#include "cjk_font.h"

const uint8_t *khicas_cjk_glyph(uint32_t cp) {
    return cjkfont::glyph(cp);
}
