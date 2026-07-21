#ifndef C79CRT_PROFILE_H
#define C79CRT_PROFILE_H

#include "c79crt/status.h"
#include "c79crt/font.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_PALETTE_SIZE 9U

typedef enum {
    C79CRT_COLOR_BACKGROUND = 0,
    C79CRT_COLOR_DEFAULT_TEXT,
    C79CRT_COLOR_DIM_TEXT,
    C79CRT_COLOR_SUCCESS,
    C79CRT_COLOR_WARNING,
    C79CRT_COLOR_ERROR,
    C79CRT_COLOR_CRITICAL,
    C79CRT_COLOR_INPUT,
    C79CRT_COLOR_CURSOR
} C79CRTColor;

typedef struct {
    const char *id;
    const char *name;
    size_t columns;
    size_t rows;
    size_t glyph_width;
    size_t glyph_height;
    size_t logical_width;
    size_t logical_height;
    size_t default_window_width;
    size_t default_window_height;
    size_t boot_origin_x;
    size_t boot_origin_y;
    size_t body_column;
    size_t status_column;
    uint32_t palette[C79CRT_PALETTE_SIZE];
    uint32_t typing_interval_ms;
    uint32_t header_interval_ms;
    uint32_t line_pause_ms;
    uint32_t section_pause_ms;
    uint8_t phosphor_decay;
    uint8_t scanline_strength;
    uint8_t noise_strength;
    uint8_t vignette_strength;
    uint8_t horizontal_spread;
    C79CRTFontId font_id;
} C79CRTProfile;

const C79CRTProfile *c79crt_profile_exidy(void);
const C79CRTProfile *c79crt_profile_clean(void);
const C79CRTProfile *c79crt_profile_operator(void);
const C79CRTProfile *c79crt_profile_demonstration(void);
const C79CRTProfile *c79crt_profile_find(const char *id);
C79CRTStatus c79crt_profile_validate(const C79CRTProfile *profile);

#endif
