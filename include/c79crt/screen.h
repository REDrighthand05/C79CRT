#ifndef C79CRT_SCREEN_H
#define C79CRT_SCREEN_H

#include "c79crt/profile.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

enum {
    C79CRT_CELL_BRIGHT = 1U << 0,
    C79CRT_CELL_INVERSE = 1U << 1,
    C79CRT_CELL_BLINK = 1U << 2
};

typedef struct {
    uint8_t character;
    uint8_t foreground;
    uint8_t background;
    uint8_t flags;
    uint8_t dirty;
    uint64_t updated_ms;
} C79CRTCell;

typedef struct C79CRTScreen C79CRTScreen;

C79CRTStatus c79crt_screen_create(
    size_t width,
    size_t height,
    C79CRTScreen **out_screen
);
void c79crt_screen_destroy(C79CRTScreen *screen);

size_t c79crt_screen_width(const C79CRTScreen *screen);
size_t c79crt_screen_height(const C79CRTScreen *screen);
size_t c79crt_screen_cursor_x(const C79CRTScreen *screen);
size_t c79crt_screen_cursor_y(const C79CRTScreen *screen);

C79CRTStatus c79crt_screen_clear(
    C79CRTScreen *screen,
    C79CRTColor foreground,
    C79CRTColor background,
    uint64_t now_ms
);
C79CRTStatus c79crt_screen_set_cursor(
    C79CRTScreen *screen,
    size_t x,
    size_t y
);
C79CRTStatus c79crt_screen_set_style(
    C79CRTScreen *screen,
    C79CRTColor foreground,
    C79CRTColor background,
    uint8_t flags
);
C79CRTStatus c79crt_screen_put_char(
    C79CRTScreen *screen,
    uint8_t character,
    uint64_t now_ms
);
C79CRTStatus c79crt_screen_write(
    C79CRTScreen *screen,
    const char *text,
    uint64_t now_ms
);
C79CRTStatus c79crt_screen_newline(
    C79CRTScreen *screen,
    uint64_t now_ms
);
C79CRTStatus c79crt_screen_scroll_up(
    C79CRTScreen *screen,
    uint64_t now_ms
);
C79CRTStatus c79crt_screen_write_at(
    C79CRTScreen *screen,
    size_t x,
    size_t y,
    C79CRTCell cell
);
C79CRTStatus c79crt_screen_read_at(
    const C79CRTScreen *screen,
    size_t x,
    size_t y,
    C79CRTCell *out_cell
);
void c79crt_screen_mark_clean(C79CRTScreen *screen);
int c79crt_screen_is_dirty(const C79CRTScreen *screen);

#endif
