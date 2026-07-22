#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t read_u32(const uint8_t value[4])
{
    return (uint32_t)value[0] | ((uint32_t)value[1] << 8U) |
        ((uint32_t)value[2] << 16U) | ((uint32_t)value[3] << 24U);
}

int main(int argc, char **argv)
{
    static const char *const files[] = {
        "contact.wav", "checking.wav", "confirm_beep.wav",
        "warning.wav", "fault.wav", "crt_sync.wav"
    };
    const char *directory;
    unsigned int index;
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 ||
                    strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-audio-check [AUDIO_DIRECTORY]");
        return 0;
    }
    if (argc > 2) {
        (void)fputs(
            "usage: c79crt-audio-check [AUDIO_DIRECTORY]\n", stderr
        );
        return 2;
    }
    directory = argc > 1 ? argv[1] : "assets/audio";
    for (index = 0U; index < sizeof(files) / sizeof(files[0]); ++index) {
        char path[512];
        uint8_t header[44];
        FILE *file;
        int written = snprintf(
            path, sizeof(path), "%s/%s", directory, files[index]
        );
        if (written < 0 || (size_t)written >= sizeof(path)) {
            return 1;
        }
        file = fopen(path, "rb");
        if (file == NULL || fread(header, 1U, sizeof(header), file) !=
            sizeof(header) || memcmp(header, "RIFF", 4U) != 0 ||
            memcmp(header + 8U, "WAVE", 4U) != 0 ||
            memcmp(header + 36U, "data", 4U) != 0) {
            if (file != NULL) {
                (void)fclose(file);
            }
            (void)fprintf(stderr, "INVALID OR MISSING %s\n", path);
            return 1;
        }
        (void)fclose(file);
        (void)printf("OK %-20s %u PCM bytes\n",
            files[index], (unsigned int)read_u32(header + 40U));
    }
    return 0;
}
