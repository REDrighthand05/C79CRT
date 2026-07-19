#ifndef C79CRT_SCREEN_H
#define C79CRT_SCREEN_H

#include <stddef.h>
#include <stdint.h>

typedef enum {
    C79CRT_STATUS_OK = 0,
    C79CRT_STATUS_INVALID_ARGUMENT,
    C79CRT_STATUS_INVALID_DIMENSIONS,
    C79CRT_STATUS_OUT_OF_MEMORY,
    C79CRT_STATUS_OUT_OF_BOUNDS
} C79CRTStatus;

typedef struct {
    char character;
    uint8_t foreground;
    uint8_t background;
    uint8_t flags;
} C79CRTCell;

typedef struct {
    size_t width;
    size_t height;
    C79CRTCell *cells;
    size_t cursor_x;
    size_t cursor_y;
} C79CRTScreen;

C79CRTStatus c79crt_screen_create(
    size_t width,
    size_t height,
    C79CRTScreen **out_screen
);

void c79crt_screen_destroy(C79CRTScreen *screen);

C79CRTStatus c79crt_screen_clear(
    C79CRTScreen *screen,
    C79CRTCell fill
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

#endif
