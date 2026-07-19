#include "c79crt/display.h"

#include <stdio.h>

int main(void)
{
    C79CRTDisplay *display = NULL;
    C79CRTCell cell;
    const C79CRTScreen *screen;
    size_t x;
    C79CRTStatus status;

    status = c79crt_display_create(c79crt_profile_exidy(), &display);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(
            stderr, "display create failed: %s\n", c79crt_status_string(status)
        );
        return 1;
    }

    (void)c79crt_display_type(display, "C79 CRT RUNTIME", 1U);
    (void)c79crt_display_wait(display, 5U);
    (void)c79crt_display_newline(display);
    (void)c79crt_display_write(display, "CORE SELF-CHECK [ OK ]");

    while (!c79crt_display_is_idle(display)) {
        status = c79crt_display_update(display, 1U, 0U);
        if (status != C79CRT_STATUS_OK) {
            (void)fprintf(
                stderr, "runtime failed: %s\n", c79crt_status_string(status)
            );
            c79crt_display_destroy(display);
            return 1;
        }
    }

    screen = c79crt_display_screen(display);
    for (x = 0U; x < 24U; ++x) {
        (void)c79crt_screen_read_at(screen, x, 0U, &cell);
        (void)putchar((int)cell.character);
    }
    (void)putchar('\n');
    (void)puts("OPCODE RUNTIME [ OK ]");

    c79crt_display_destroy(display);
    return 0;
}
