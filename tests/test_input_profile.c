#include "c79crt/input.h"
#include "c79crt/profile.h"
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
    C79CRTInputLine editor;
    C79CRTProfile invalid;
    char output[C79CRT_INPUT_CAPACITY];
    int submitted = 0;
    int passed = 1;

    passed &= check(
        c79crt_screen_create(20U, 4U, &screen) == C79CRT_STATUS_OK,
        "create input screen"
    );
    c79crt_input_line_init(&editor);
    passed &= check(
        c79crt_input_line_begin(&editor, screen) == C79CRT_STATUS_OK,
        "begin input"
    );
    passed &= check(
        c79crt_input_line_handle(
            &editor, screen, 'a', 1U,
            output, sizeof(output), &submitted
        ) == C79CRT_STATUS_OK && !submitted,
        "append character"
    );
    passed &= check(
        c79crt_input_line_handle(
            &editor, screen, 'b', 2U,
            output, sizeof(output), &submitted
        ) == C79CRT_STATUS_OK,
        "append second character"
    );
    passed &= check(
        c79crt_input_line_handle(
            &editor, screen, '\b', 3U,
            output, sizeof(output), &submitted
        ) == C79CRT_STATUS_OK && editor.length == 1U,
        "backspace"
    );
    passed &= check(
        c79crt_input_line_handle(
            &editor, screen, '\r', 4U,
            output, sizeof(output), &submitted
        ) == C79CRT_STATUS_OK && submitted && strcmp(output, "a") == 0,
        "submit bounded line"
    );

    invalid = *c79crt_profile_exidy();
    invalid.glyph_width = 7U;
    invalid.logical_width = invalid.columns * invalid.glyph_width;
    passed &= check(
        c79crt_profile_validate(&invalid) == C79CRT_STATUS_PROFILE_FAILURE,
        "reject non-v1 glyph geometry"
    );
    invalid = *c79crt_profile_exidy();
    invalid.status_column = invalid.columns;
    passed &= check(
        c79crt_profile_validate(&invalid) == C79CRT_STATUS_PROFILE_FAILURE,
        "reject invalid layout column"
    );

    c79crt_screen_destroy(screen);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: input editor and profile validation");
    return 0;
}
