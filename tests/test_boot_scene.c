#include "c79crt/boot_scene.h"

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

static int row_text_equals(
    const C79CRTScreen *screen,
    size_t x,
    size_t y,
    const char *text
)
{
    size_t index;
    for (index = 0U; text[index] != '\0'; ++index) {
        C79CRTCell cell;
        if (c79crt_screen_read_at(screen, x + index, y, &cell) !=
                C79CRT_STATUS_OK ||
            cell.character != (uint8_t)text[index]) {
            return 0;
        }
    }
    return 1;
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
    passed &= check(
        row_text_equals(
            screen, 10U, 10U, "BEGIN MEMORY BOARD, SCREEN MODEL"
        ),
        "C79 memory label remains intact after status backfill"
    );
    passed &= check(
        row_text_equals(
            screen, 10U, 16U, "BEGIN CPU/SYSTEM BOARDS, RUNTIME"
        ),
        "C79 runtime label remains intact after status backfill"
    );
    passed &= check(
        row_text_equals(screen, 12U, 24U, "Ready to receive."),
        "final ready line is complete"
    );
    passed &= check(
        cell_equals(screen, 29U, 24U, ' ', C79CRT_COLOR_DEFAULT_TEXT),
        "final ready line clears the previous diagnostic tail"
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

    report.memory_ok = 1;
    passed &= check(c79crt_display_reset(display, 0U) == C79CRT_STATUS_OK,
        "reset before reference scene");
    passed &= check(
        c79crt_boot_scene_enqueue(
            display, &report, C79CRT_BOOT_SCENE_REFERENCE
        ) == C79CRT_STATUS_OK,
        "enqueue reference scene"
    );
    for (tick = 0U; tick < 400U &&
         !c79crt_display_is_idle(display); ++tick) {
        passed &= check(
            c79crt_display_update(
                display, 100U, 200U + (uint64_t)tick * 100U
            ) == C79CRT_STATUS_OK,
            "advance reference scene"
        );
    }
    passed &= check(
        row_text_equals(
            screen, 10U, 10U, "BEGIN MEMORY BOARD, Memory Address"
        ),
        "reference memory label remains intact after status backfill"
    );
    passed &= check(
        row_text_equals(
            screen, 10U, 16U,
            "BEGIN CPU/SYSTEM BOARDS, Line Exchange"
        ),
        "reference system label remains intact after status backfill"
    );

    c79crt_display_destroy(display);
    display = NULL;
    passed &= check(
        c79crt_display_create(c79crt_profile_clean(), &display) ==
            C79CRT_STATUS_OK,
        "create clean-profile display"
    );
    passed &= check(
        c79crt_boot_scene_enqueue(
            display, &report, C79CRT_BOOT_SCENE_C79
        ) == C79CRT_STATUS_OK,
        "enqueue C79 scene with clean profile"
    );
    for (tick = 0U; tick < 400U &&
         !c79crt_display_is_idle(display); ++tick) {
        passed &= check(
            c79crt_display_update(
                display, 100U, 200U + (uint64_t)tick * 100U
            ) == C79CRT_STATUS_OK,
            "advance clean-profile C79 scene"
        );
    }
    screen = c79crt_display_screen(display);
    passed &= check(
        row_text_equals(
            screen, 4U, 10U, "BEGIN MEMORY BOARD, SCREEN MODEL"
        ),
        "clean-profile memory label remains intact"
    );
    passed &= check(
        cell_equals(
            screen, 4U, 10U, 'B', C79CRT_COLOR_DEFAULT_TEXT
        ) && cell_equals(
            screen, 24U, 10U, 'S', C79CRT_COLOR_DEFAULT_TEXT
        ),
        "clean-profile diagnostic label keeps one foreground color"
    );
    passed &= check(
        row_text_equals(
            screen, 4U, 16U, "BEGIN CPU/SYSTEM BOARDS, RUNTIME"
        ),
        "clean-profile runtime label remains intact"
    );
    c79crt_display_destroy(display);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: boot scene pacing and report-dependent status");
    return 0;
}
