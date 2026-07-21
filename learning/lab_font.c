#include "c79crt/font.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    uint8_t glyph[C79CRT_GLYPH_HEIGHT];
    uint8_t character = (uint8_t)(argc > 1 ? argv[1][0] : 'A');
    size_t y;
    c79crt_font_glyph(C79CRT_FONT_EXIDY, character, glyph);
    (void)printf("Exidy 8x16 glyph '%c'\n", character);
    for (y = 0U; y < C79CRT_GLYPH_HEIGHT; ++y) {
        uint8_t mask;
        for (mask = 0x80U; mask != 0U; mask >>= 1U) {
            (void)putchar((glyph[y] & mask) != 0U ? '#' : '.');
        }
        (void)putchar('\n');
    }
    return 0;
}
