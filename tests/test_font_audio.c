#include "c79crt/font.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    uint8_t normal[16];
    uint8_t exidy[16];
    unsigned int character;
    static const char *asset_names[] = {
        "contact.wav", "checking.wav", "confirm_beep.wav",
        "warning.wav", "fault.wav", "crt_sync.wav"
    };
    char path[1024];
    size_t asset_index;
    if (argc != 2) {
        return 2;
    }
    c79crt_font_glyph(C79CRT_FONT_DEFAULT, (uint8_t)'M', normal);
    c79crt_font_glyph(C79CRT_FONT_EXIDY, (uint8_t)'M', exidy);
    if (memcmp(normal, exidy, sizeof(normal)) == 0) {
        (void)fputs("FAIL: Exidy font must differ from default\n", stderr);
        return 1;
    }
    for (character = (unsigned int)'!'; character <= (unsigned int)'~';
         ++character) {
        size_t row;
        int has_pixel = 0;
        c79crt_font_glyph(
            C79CRT_FONT_EXIDY, (uint8_t)character, exidy
        );
        for (row = 0U; row < C79CRT_GLYPH_HEIGHT; ++row) {
            has_pixel |= exidy[row] != 0U;
        }
        if (!has_pixel) {
            (void)fprintf(
                stderr, "FAIL: Exidy ASCII glyph %u is empty\n", character
            );
            return 1;
        }
    }
    for (asset_index = 0U;
         asset_index < sizeof(asset_names) / sizeof(asset_names[0]);
         ++asset_index) {
        FILE *asset;
        int written = snprintf(
            path, sizeof(path), "%s/%s", argv[1], asset_names[asset_index]
        );
        if (written < 0 || (size_t)written >= sizeof(path)) {
            return 1;
        }
        asset = fopen(path, "rb");
        if (asset == NULL || fgetc(asset) != 'R' || fgetc(asset) != 'I') {
            if (asset != NULL) {
                (void)fclose(asset);
            }
            (void)fprintf(stderr, "FAIL: WAV asset unavailable: %s\n", path);
            return 1;
        }
        (void)fclose(asset);
    }
    (void)puts("PASS: Exidy font and six semantic audio assets");
    return 0;
}
