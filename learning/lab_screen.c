#include "c79crt/screen.h"

#include <stdio.h>

int main(void)
{
    C79CRTScreen *screen = NULL;
    C79CRTCell cell;
    size_t x;
    size_t y;
    if (c79crt_screen_create(12U, 4U, &screen) != C79CRT_STATUS_OK) {
        return 1;
    }
    (void)c79crt_screen_set_style(
        screen, C79CRT_COLOR_SUCCESS, C79CRT_COLOR_BACKGROUND, 0U
    );
    (void)c79crt_screen_write(screen, "CELL->SCREEN", 10U);
    (void)c79crt_screen_newline(screen, 20U);
    (void)c79crt_screen_write(screen, "ROW TWO", 30U);
    for (y = 0U; y < c79crt_screen_height(screen); ++y) {
        for (x = 0U; x < c79crt_screen_width(screen); ++x) {
            (void)c79crt_screen_read_at(screen, x, y, &cell);
            (void)putchar(cell.character);
        }
        (void)putchar('\n');
    }
    c79crt_screen_destroy(screen);
    return 0;
}
