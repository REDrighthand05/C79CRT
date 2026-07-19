#include "golden_scenes.h"

#include <stdio.h>

int main(int argc, char **argv)
{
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
