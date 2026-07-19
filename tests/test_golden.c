#include "golden_scenes.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc != 2) {
        (void)fprintf(stderr, "FAIL: golden directory required\n");
        return 2;
    }
    if (!c79crt_golden_verify_all(argv[1])) {
        return 1;
    }
    (void)puts("PASS: six deterministic clean-frame golden images");
    return 0;
}
