#include "golden_scenes.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                      strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-golden OUTPUT_DIRECTORY");
        return 0;
    }
    if (argc != 2) {
        (void)fprintf(stderr, "usage: c79crt-golden OUTPUT_DIRECTORY\n");
        return 2;
    }
    if (!c79crt_golden_write_all(argv[1])) {
        (void)fprintf(stderr, "failed to write golden frames\n");
        return 1;
    }
    (void)printf("WROTE golden frames to %s\n", argv[1]);
    return 0;
}
