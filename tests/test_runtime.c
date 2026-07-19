#include "c79crt/display.h"

#include <stdio.h>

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
    C79CRTDisplay *display = NULL;
    C79CRTCell cell;
    const C79CRTScreen *screen;
    int passed = 1;

    passed &= check(
        c79crt_display_create(c79crt_profile_exidy(), &display) ==
            C79CRT_STATUS_OK,
        "create display"
    );
    passed &= check(
        c79crt_display_type(display, "ABC", 10U) == C79CRT_STATUS_OK,
        "enqueue typed text"
    );
    passed &= check(
        c79crt_display_wait(display, 20U) == C79CRT_STATUS_OK,
        "enqueue wait"
    );
    passed &= check(
        c79crt_display_write(display, "D") == C79CRT_STATUS_OK,
        "enqueue final text"
    );

    screen = c79crt_display_screen(display);
    passed &= check(
        c79crt_display_update(display, 9U, 9U) == C79CRT_STATUS_OK,
        "advance before interval"
    );
    (void)c79crt_screen_read_at(screen, 0U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)' ', "nothing typed early");

    passed &= check(
        c79crt_display_update(display, 1U, 10U) == C79CRT_STATUS_OK,
        "reach first interval"
    );
    (void)c79crt_screen_read_at(screen, 0U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)'A', "first character typed");

    passed &= check(
        c79crt_display_update(display, 20U, 30U) == C79CRT_STATUS_OK,
        "complete typed text"
    );
    (void)c79crt_screen_read_at(screen, 2U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)'C', "third character typed");
    (void)c79crt_screen_read_at(screen, 3U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)' ', "wait did not block");

    passed &= check(
        c79crt_display_update(display, 19U, 49U) == C79CRT_STATUS_OK,
        "wait still active"
    );
    (void)c79crt_screen_read_at(screen, 3U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)' ', "final op still queued");

    passed &= check(
        c79crt_display_update(display, 1U, 50U) == C79CRT_STATUS_OK,
        "wait completes"
    );
    (void)c79crt_screen_read_at(screen, 3U, 0U, &cell);
    passed &= check(cell.character == (uint8_t)'D', "ordered operation");
    passed &= check(c79crt_display_is_idle(display), "runtime idle");

    c79crt_display_destroy(display);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: deterministic runtime");
    return 0;
}
