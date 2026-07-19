#include "c79crt/screen.h"

#include <stdio.h>

static int expect(int condition, const char *message)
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
    C79CRTCell written = {'A', 1U, 0U, 0U};
    C79CRTCell blank = {' ', 0U, 0U, 0U};
    C79CRTCell observed = {0};
    int passed = 1;

    passed = passed && expect(
        c79crt_screen_create(80U, 25U, &screen) == C79CRT_STATUS_OK,
        "create 80x25 screen"
    );
    passed = passed && expect(screen != NULL, "create returns a screen");
    if (screen != NULL) {
        passed = passed && expect(screen->width == 80U, "width is 80");
        passed = passed && expect(screen->height == 25U, "height is 25");
        passed = passed && expect(
            c79crt_screen_write_at(screen, 3U, 1U, written) == C79CRT_STATUS_OK,
            "write second row fourth column"
        );
        passed = passed && expect(
            c79crt_screen_read_at(screen, 3U, 1U, &observed) == C79CRT_STATUS_OK,
            "read second row fourth column"
        );
        passed = passed && expect(
            observed.character == 'A' &&
            observed.foreground == 1U &&
            observed.background == 0U,
            "read cell matches written cell"
        );
        passed = passed && expect(
            c79crt_screen_read_at(screen, 80U, 0U, &observed) ==
            C79CRT_STATUS_OUT_OF_BOUNDS,
            "reject x outside screen"
        );
        passed = passed && expect(
            c79crt_screen_read_at(screen, 0U, 25U, &observed) ==
            C79CRT_STATUS_OUT_OF_BOUNDS,
            "reject y outside screen"
        );
        passed = passed && expect(
            c79crt_screen_clear(screen, blank) == C79CRT_STATUS_OK,
            "clear screen"
        );
        passed = passed && expect(
            c79crt_screen_read_at(screen, 3U, 1U, &observed) == C79CRT_STATUS_OK &&
            observed.character == ' ',
            "clear replaces cells"
        );
        c79crt_screen_destroy(screen);
    }

    passed = passed && expect(
        c79crt_screen_create(0U, 25U, &screen) ==
        C79CRT_STATUS_INVALID_DIMENSIONS &&
        screen == NULL,
        "reject zero width"
    );

    if (!passed) {
        return 1;
    }

    (void)puts("PASS: screen model");
    return 0;
}
