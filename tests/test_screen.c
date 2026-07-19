#include "c79crt/screen.h"

#include <stdio.h>
#include <string.h>

static int check(int condition, const char *message)
{
    if (!condition) {
        (void)fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

int main(void)
{
    C79CRTScreen *screen = NULL;
    C79CRTCell cell;
    size_t x;
    int passed = 1;

    passed &= check(
        c79crt_screen_create(8U, 3U, &screen) == C79CRT_STATUS_OK,
        "create screen"
    );
    passed &= check(c79crt_screen_width(screen) == 8U, "width");
    passed &= check(c79crt_screen_height(screen) == 3U, "height");
    passed &= check(
        c79crt_screen_set_cursor(screen, 8U, 0U) ==
            C79CRT_STATUS_OUT_OF_BOUNDS,
        "reject invalid cursor"
    );

    passed &= check(
        c79crt_screen_write(screen, "ABCDEFGH", 10U) == C79CRT_STATUS_OK,
        "write full row and wrap"
    );
    passed &= check(
        c79crt_screen_cursor_x(screen) == 0U &&
        c79crt_screen_cursor_y(screen) == 1U,
        "cursor wrapped"
    );

    passed &= check(
        c79crt_screen_write(screen, "row2\nrow3\nover", 20U) ==
            C79CRT_STATUS_OK,
        "write and scroll"
    );
    passed &= check(
        c79crt_screen_read_at(screen, 0U, 0U, &cell) == C79CRT_STATUS_OK &&
        cell.character == (uint8_t)'r',
        "scroll moved second row to top"
    );

    passed &= check(
        c79crt_screen_set_cursor(screen, 0U, 2U) == C79CRT_STATUS_OK,
        "set cursor last row"
    );
    passed &= check(
        c79crt_screen_put_char(screen, 1U, 30U) == C79CRT_STATUS_OK,
        "unsupported character uses fallback"
    );
    passed &= check(
        c79crt_screen_read_at(screen, 0U, 2U, &cell) == C79CRT_STATUS_OK &&
        cell.character == (uint8_t)'?',
        "fallback is question mark"
    );

    passed &= check(
        c79crt_screen_clear(
            screen,
            C79CRT_COLOR_DEFAULT_TEXT,
            C79CRT_COLOR_BACKGROUND,
            40U
        ) == C79CRT_STATUS_OK,
        "clear"
    );
    for (x = 0U; x < 8U; ++x) {
        passed &= check(
            c79crt_screen_read_at(screen, x, 0U, &cell) == C79CRT_STATUS_OK &&
            cell.character == (uint8_t)' ',
            "clear blank"
        );
    }
    passed &= check(c79crt_screen_is_dirty(screen), "screen dirty");
    c79crt_screen_mark_clean(screen);
    passed &= check(!c79crt_screen_is_dirty(screen), "mark clean");

    c79crt_screen_destroy(screen);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: complete screen model");
    return 0;
}
