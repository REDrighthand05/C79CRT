#include "c79crt/screen.h"

#include <stdint.h>
#include <stdlib.h>

static C79CRTStatus c79crt_screen_index(
    const C79CRTScreen *screen,
    size_t x,
    size_t y,
    size_t *out_index
)
{
    if (screen == NULL || out_index == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }

    if (x >= screen->width || y >= screen->height) {
        return C79CRT_STATUS_OUT_OF_BOUNDS;
    }

    *out_index = (y * screen->width) + x;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_create(
    size_t width,
    size_t height,
    C79CRTScreen **out_screen
)
{
    C79CRTScreen *screen;
    size_t cell_count;

    if (out_screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_screen = NULL;

    if (width == 0U || height == 0U) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }
    if (height > (SIZE_MAX / width)) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }

    cell_count = width * height;
    if (cell_count > (SIZE_MAX / sizeof(C79CRTCell))) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }

    screen = (C79CRTScreen *)malloc(sizeof(*screen));
    if (screen == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }

    screen->cells = (C79CRTCell *)calloc(cell_count, sizeof(*screen->cells));
    if (screen->cells == NULL) {
        free(screen);
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }

    screen->width = width;
    screen->height = height;
    screen->cursor_x = 0U;
    screen->cursor_y = 0U;
    *out_screen = screen;

    return C79CRT_STATUS_OK;
}

void c79crt_screen_destroy(C79CRTScreen *screen)
{
    if (screen == NULL) {
        return;
    }

    free(screen->cells);
    free(screen);
}

C79CRTStatus c79crt_screen_clear(
    C79CRTScreen *screen,
    C79CRTCell fill
)
{
    size_t index;
    size_t cell_count;

    if (screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }

    cell_count = screen->width * screen->height;
    for (index = 0U; index < cell_count; ++index) {
        screen->cells[index] = fill;
    }

    screen->cursor_x = 0U;
    screen->cursor_y = 0U;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_write_at(
    C79CRTScreen *screen,
    size_t x,
    size_t y,
    C79CRTCell cell
)
{
    size_t index;
    C79CRTStatus status;

    status = c79crt_screen_index(screen, x, y, &index);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }

    screen->cells[index] = cell;
    screen->cursor_x = x;
    screen->cursor_y = y;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_read_at(
    const C79CRTScreen *screen,
    size_t x,
    size_t y,
    C79CRTCell *out_cell
)
{
    size_t index;
    C79CRTStatus status;

    if (out_cell == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }

    status = c79crt_screen_index(screen, x, y, &index);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }

    *out_cell = screen->cells[index];
    return C79CRT_STATUS_OK;
}
