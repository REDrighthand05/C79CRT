#include "c79crt/font.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    uint8_t normal[16];
    uint8_t exidy[16];
    FILE *asset;
    if (argc != 2) {
        return 2;
    }
    c79crt_font_glyph(C79CRT_FONT_DEFAULT, (uint8_t)'M', normal);
    c79crt_font_glyph(C79CRT_FONT_EXIDY, (uint8_t)'M', exidy);
    if (memcmp(normal, exidy, sizeof(normal)) == 0) {
        (void)fputs("FAIL: Exidy font must differ from default\n", stderr);
        return 1;
    }
    asset = fopen(argv[1], "rb");
    if (asset == NULL || fgetc(asset) != 'R' || fgetc(asset) != 'I') {
        if (asset != NULL) {
            (void)fclose(asset);
        }
        (void)fputs("FAIL: bundled WAV asset unavailable\n", stderr);
        return 1;
    }
    (void)fclose(asset);
    (void)puts("PASS: Exidy font and audio asset");
    return 0;
}
