#include "c79crt/font.h"

/* A hand-tuned terminal treatment: the original 5x7 source remains intact,
 * while this profile closes thin gaps and moves the glyph one pixel left. */
void c79crt_exidy_font_glyph(uint8_t character, uint8_t rows[16])
{
    size_t row;
    c79crt_bitmap_font_glyph(character, rows);
    for (row = 0U; row < C79CRT_GLYPH_HEIGHT; ++row) {
        uint8_t source = rows[row];
        rows[row] = (uint8_t)(source | (source << 1U) | (source >> 1U));
    }
}
