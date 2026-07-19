#ifndef C79CRT_FONT_H
#define C79CRT_FONT_H

#include <stdint.h>

#define C79CRT_GLYPH_WIDTH 8U
#define C79CRT_GLYPH_HEIGHT 16U

typedef enum {
    C79CRT_FONT_DEFAULT = 0,
    C79CRT_FONT_EXIDY
} C79CRTFontId;

void c79crt_bitmap_font_glyph(uint8_t character, uint8_t rows[16]);
void c79crt_exidy_font_glyph(uint8_t character, uint8_t rows[16]);
void c79crt_font_glyph(
    C79CRTFontId font_id,
    uint8_t character,
    uint8_t rows[16]
);

#endif
