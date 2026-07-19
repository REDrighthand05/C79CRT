#include "c79crt/screen.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct C79CRTScreen {
    size_t width;
    size_t height;
    C79CRTCell *cells;
    size_t cursor_x;
    size_t cursor_y;
    uint8_t foreground;
    uint8_t background;
    uint8_t flags;
    int dirty;
};

static C79CRTStatus screen_index(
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
    *out_index = y * screen->width + x;
    return C79CRT_STATUS_OK;
}

static C79CRTCell make_blank(const C79CRTScreen *screen, uint64_t now_ms)
{
    C79CRTCell cell;
    cell.character = (uint8_t)' ';
    cell.foreground = screen->foreground;
    cell.background = screen->background;
    cell.flags = 0U;
    cell.dirty = 1U;
    cell.updated_ms = now_ms;
    return cell;
}

C79CRTStatus c79crt_screen_create(
    size_t width,
    size_t height,
    C79CRTScreen **out_screen
)
{
    C79CRTScreen *screen;
    size_t count;

    if (out_screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_screen = NULL;
    if (width == 0U || height == 0U || height > SIZE_MAX / width) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }
    count = width * height;
    if (count > SIZE_MAX / sizeof(C79CRTCell)) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }

    screen = (C79CRTScreen *)calloc(1U, sizeof(*screen));
    if (screen == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    screen->cells = (C79CRTCell *)calloc(count, sizeof(*screen->cells));
    if (screen->cells == NULL) {
        free(screen);
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }

    screen->width = width;
    screen->height = height;
    screen->foreground = (uint8_t)C79CRT_COLOR_DEFAULT_TEXT;
    screen->background = (uint8_t)C79CRT_COLOR_BACKGROUND;
    (void)c79crt_screen_clear(
        screen,
        C79CRT_COLOR_DEFAULT_TEXT,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    *out_screen = screen;
    return C79CRT_STATUS_OK;
}

void c79crt_screen_destroy(C79CRTScreen *screen)
{
    if (screen != NULL) {
        free(screen->cells);
        free(screen);
    }
}

size_t c79crt_screen_width(const C79CRTScreen *screen)
{
    return screen != NULL ? screen->width : 0U;
}

size_t c79crt_screen_height(const C79CRTScreen *screen)
{
    return screen != NULL ? screen->height : 0U;
}

size_t c79crt_screen_cursor_x(const C79CRTScreen *screen)
{
    return screen != NULL ? screen->cursor_x : 0U;
}

size_t c79crt_screen_cursor_y(const C79CRTScreen *screen)
{
    return screen != NULL ? screen->cursor_y : 0U;
}

C79CRTStatus c79crt_screen_clear(
    C79CRTScreen *screen,
    C79CRTColor foreground,
    C79CRTColor background,
    uint64_t now_ms
)
{
    size_t index;
    size_t count;
    C79CRTCell blank;

    if (screen == NULL || foreground >= C79CRT_PALETTE_SIZE ||
        background >= C79CRT_PALETTE_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    screen->foreground = (uint8_t)foreground;
    screen->background = (uint8_t)background;
    screen->flags = 0U;
    blank = make_blank(screen, now_ms);
    count = screen->width * screen->height;
    for (index = 0U; index < count; ++index) {
        screen->cells[index] = blank;
    }
    screen->cursor_x = 0U;
    screen->cursor_y = 0U;
    screen->dirty = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_set_cursor(
    C79CRTScreen *screen,
    size_t x,
    size_t y
)
{
    if (screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (x >= screen->width || y >= screen->height) {
        return C79CRT_STATUS_OUT_OF_BOUNDS;
    }
    screen->cursor_x = x;
    screen->cursor_y = y;
    screen->dirty = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_set_style(
    C79CRTScreen *screen,
    C79CRTColor foreground,
    C79CRTColor background,
    uint8_t flags
)
{
    if (screen == NULL || foreground >= C79CRT_PALETTE_SIZE ||
        background >= C79CRT_PALETTE_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    screen->foreground = (uint8_t)foreground;
    screen->background = (uint8_t)background;
    screen->flags = flags;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_scroll_up(
    C79CRTScreen *screen,
    uint64_t now_ms
)
{
    size_t row_bytes;
    size_t x;
    size_t last_row;
    C79CRTCell blank;

    if (screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    row_bytes = screen->width * sizeof(*screen->cells);
    if (screen->height > 1U) {
        memmove(
            screen->cells,
            screen->cells + screen->width,
            row_bytes * (screen->height - 1U)
        );
    }
    last_row = (screen->height - 1U) * screen->width;
    blank = make_blank(screen, now_ms);
    for (x = 0U; x < screen->width; ++x) {
        screen->cells[last_row + x] = blank;
    }
    screen->cursor_y = screen->height - 1U;
    screen->cursor_x = 0U;
    screen->dirty = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_newline(
    C79CRTScreen *screen,
    uint64_t now_ms
)
{
    if (screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    screen->cursor_x = 0U;
    if (screen->cursor_y + 1U >= screen->height) {
        return c79crt_screen_scroll_up(screen, now_ms);
    }
    ++screen->cursor_y;
    screen->dirty = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_put_char(
    C79CRTScreen *screen,
    uint8_t character,
    uint64_t now_ms
)
{
    size_t index;
    C79CRTCell cell;

    if (screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (character == (uint8_t)'\n') {
        return c79crt_screen_newline(screen, now_ms);
    }
    if (character == (uint8_t)'\r') {
        screen->cursor_x = 0U;
        screen->dirty = 1;
        return C79CRT_STATUS_OK;
    }
    if (character < 32U || character > 126U) {
        character = (uint8_t)'?';
    }

    index = screen->cursor_y * screen->width + screen->cursor_x;
    cell.character = character;
    cell.foreground = screen->foreground;
    cell.background = screen->background;
    cell.flags = screen->flags;
    cell.dirty = 1U;
    cell.updated_ms = now_ms;
    screen->cells[index] = cell;
    screen->dirty = 1;

    if (screen->cursor_x + 1U >= screen->width) {
        return c79crt_screen_newline(screen, now_ms);
    }
    ++screen->cursor_x;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_screen_write(
    C79CRTScreen *screen,
    const char *text,
    uint64_t now_ms
)
{
    size_t index;
    C79CRTStatus status;

    if (screen == NULL || text == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    for (index = 0U; text[index] != '\0'; ++index) {
        status = c79crt_screen_put_char(screen, (uint8_t)text[index], now_ms);
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
    }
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
    C79CRTStatus status = screen_index(screen, x, y, &index);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (cell.character < 32U || cell.character > 126U) {
        cell.character = (uint8_t)'?';
    }
    cell.dirty = 1U;
    screen->cells[index] = cell;
    screen->dirty = 1;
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
    status = screen_index(screen, x, y, &index);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    *out_cell = screen->cells[index];
    return C79CRT_STATUS_OK;
}

void c79crt_screen_mark_clean(C79CRTScreen *screen)
{
    size_t index;
    size_t count;

    if (screen == NULL) {
        return;
    }
    count = screen->width * screen->height;
    for (index = 0U; index < count; ++index) {
        screen->cells[index].dirty = 0U;
    }
    screen->dirty = 0;
}

int c79crt_screen_is_dirty(const C79CRTScreen *screen)
{
    return screen != NULL ? screen->dirty : 0;
}
