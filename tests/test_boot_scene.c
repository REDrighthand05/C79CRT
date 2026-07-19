#include "c79crt/boot_scene.h"

#include <stdio.h>

static int check(int condition, const char *message)
{
    if (!condition) {
        (void)fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

static int cell_equals(
    const C79CRTScreen *screen,
    size_t x,
    size_t y,
    char value,
    C79CRTColor color
)
{
    C79CRTCell cell;
    return c79crt_screen_read_at(screen, x, y, &cell) == C79CRT_STATUS_OK &&
        cell.character == (uint8_t)value && cell.foreground == (uint8_t)color;
}

int main(void)
{
    C79CRTDisplay *display = NULL;
    C79CRTBootReport report = {1, 1, 1, 1, 1, 0};
    const C79CRTScreen *screen;
    int passed = 1;
    unsigned int tick;

    passed &= check(
        c79crt_display_create(c79crt_profile_exidy(), &display) ==
            C79CRT_STATUS_OK,
        "create display"
    );
    passed &= check(
        c79crt_boot_scene_enqueue(
            display, &report, C79CRT_BOOT_SCENE_C79
        ) == C79CRT_STATUS_OK,
        "enqueue c79 scene"
    );
    screen = c79crt_display_screen(display);
    passed &= check(
        c79crt_display_update(display, 100U, 100U) == C79CRT_STATUS_OK,
        "advance initial wait"
    );
    passed &= check(
        cell_equals(screen, 10U, 2U, ' ', C79CRT_COLOR_DEFAULT_TEXT),
        "header remains typed rather than pre-rendered"
    );

    for (tick = 0U; tick < 400U &&
         !c79crt_display_is_idle(display); ++tick) {
        passed &= check(
            c79crt_display_update(
                display, 100U, 200U + (uint64_t)tick * 100U
            ) == C79CRT_STATUS_OK,
            "advance scene"
        );
    }
    passed &= check(c79crt_display_is_idle(display), "scene eventually completes");
    passed &= check(
        cell_equals(screen, 10U, 10U, 'B', C79CRT_COLOR_DEFAULT_TEXT),
        "memory label appears at scene row"
    );
    passed &= check(
        cell_equals(screen, 48U, 10U, '[', C79CRT_COLOR_SUCCESS),
        "memory result is shown after diagnostic work"
    );

    report.memory_ok = 0;
    passed &= check(c79crt_display_reset(display, 0U) == C79CRT_STATUS_OK,
        "reset display");
    passed &= check(
        c79crt_boot_scene_enqueue(
            display, &report, C79CRT_BOOT_SCENE_C79
        ) == C79CRT_STATUS_OK,
        "enqueue failed memory scene"
    );
    for (tick = 0U; tick < 400U &&
         !c79crt_display_is_idle(display); ++tick) {
        passed &= check(
            c79crt_display_update(
                display, 100U, 200U + (uint64_t)tick * 100U
            ) == C79CRT_STATUS_OK,
            "advance failed scene"
        );
    }
    passed &= check(
        cell_equals(screen, 48U, 10U, '[', C79CRT_COLOR_CRITICAL),
        "failed report maps to critical status"
    );

    c79crt_display_destroy(display);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: boot scene pacing and report-dependent status");
    return 0;
}
