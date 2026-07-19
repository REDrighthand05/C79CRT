#include "c79crt/screen.h"

#include <stdio.h>

static C79CRTStatus write_ascii(
    C79CRTScreen *screen,
    size_t x,
    size_t y,
    const char *text,
    C79CRTCell style
)
{
    size_t offset;

    if (screen == NULL || text == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }

    for (offset = 0U; text[offset] != '\0'; ++offset) {
        C79CRTCell cell = style;
        cell.character = text[offset];
        if (c79crt_screen_write_at(screen, x + offset, y, cell) !=
            C79CRT_STATUS_OK) {
            return C79CRT_STATUS_OUT_OF_BOUNDS;
        }
    }

    return C79CRT_STATUS_OK;
}

int main(void)
{
    C79CRTScreen *screen = NULL;
    C79CRTCell observed = {0};
    C79CRTCell normal = {' ', 1U, 0U, 0U};
    size_t x;

    if (c79crt_screen_create(80U, 25U, &screen) != C79CRT_STATUS_OK) {
        (void)puts("SCREEN CREATE [ FAIL ]");
        return 1;
    }

    if (write_ascii(screen, 0U, 0U, "C79 CRT SCREEN MODEL", normal) !=
        C79CRT_STATUS_OK) {
        c79crt_screen_destroy(screen);
        (void)puts("SCREEN WRITE [ FAIL ]");
        return 1;
    }

    (void)puts("C79 CRT SCREEN MODEL");
    (void)puts("--------------------");
    for (x = 0U; x < 20U; ++x) {
        if (c79crt_screen_read_at(screen, x, 0U, &observed) !=
            C79CRT_STATUS_OK) {
            c79crt_screen_destroy(screen);
            (void)puts("SCREEN READ [ FAIL ]");
            return 1;
        }
        (void)putchar(observed.character);
    }
    (void)putchar('\n');
    (void)puts("80 x 25 grid = 2,000 Cell values");
    (void)puts("SCREEN MODEL [ OK ]");

    c79crt_screen_destroy(screen);

    return 0;
}
