#include "c79crt/render.h"
#include "c79crt/screen.h"
#include "c79crt/status.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *path;
    const C79CRTProfile *profile = c79crt_profile_demonstration();
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTStatus status;
    uint8_t character;
    size_t x = 2U;
    size_t y = 2U;

    if (argc > 1 && (strcmp(argv[1], "--help") == 0 ||
                    strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-font-viewer [OUTPUT.bmp]");
        return 0;
    }
    if (argc > 2) {
        (void)fputs("usage: c79crt-font-viewer [OUTPUT.bmp]\n", stderr);
        return 2;
    }
    path = argc > 1 ? argv[1] : "c79crt-font.bmp";

    status = c79crt_screen_create(profile->columns, profile->rows, &screen);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_screen_clear(
            screen,
            C79CRT_COLOR_DEFAULT_TEXT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
    }
    for (character = (uint8_t)' '; status == C79CRT_STATUS_OK &&
         character <= (uint8_t)'~'; ++character) {
        status = c79crt_screen_set_cursor(screen, x, y);
        if (status == C79CRT_STATUS_OK) {
            status = c79crt_screen_put_char(screen, character, 0U);
        }
        x += 3U;
        if (x + 2U >= profile->columns) {
            x = 2U;
            y += 2U;
        }
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_render(renderer, screen, 0);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_surface_write_bmp(
            c79crt_renderer_surface(renderer), path
        );
    }
    c79crt_renderer_destroy(renderer);
    c79crt_screen_destroy(screen);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "font viewer failed: %s\n",
            c79crt_status_string(status));
        return 1;
    }
    (void)printf("WROTE %s\n", path);
    return 0;
}
