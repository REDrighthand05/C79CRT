#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SAMPLE_RATE 22050U
#define MAX_SECONDS 2U

typedef enum {
    WAVE_CONTACT = 0,
    WAVE_CHECKING,
    WAVE_CONFIRM,
    WAVE_WARNING,
    WAVE_FAULT,
    WAVE_CRT_SYNC
} WaveKind;

static void write_u16(FILE *file, uint16_t value)
{
    (void)fputc((int)(value & 0xFFU), file);
    (void)fputc((int)((value >> 8U) & 0xFFU), file);
}

static void write_u32(FILE *file, uint32_t value)
{
    write_u16(file, (uint16_t)(value & 0xFFFFU));
    write_u16(file, (uint16_t)((value >> 16U) & 0xFFFFU));
}

static int32_t triangle(uint32_t phase)
{
    uint32_t position = (phase >> 16U) & 0xFFFFU;
    int32_t value = position < 32768U ?
        (int32_t)position : (int32_t)(65535U - position);
    return value * 2 - 32767;
}

static int16_t clamp_sample(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return (int16_t)value;
}

static int32_t envelope(uint32_t sample, uint32_t count)
{
    return count == 0U ? 0 :
        (int32_t)(((uint64_t)(count - sample) * 32767U) / count);
}

static uint32_t duration_ms(WaveKind kind)
{
    static const uint32_t values[] = {240U, 180U, 130U, 410U, 520U, 620U};
    return values[(unsigned int)kind];
}

static int16_t generate_sample(
    WaveKind kind,
    uint32_t sample,
    uint32_t count,
    uint32_t *noise_state
)
{
    uint32_t base_frequency = 120U;
    uint32_t phase;
    int32_t value;
    int32_t gain = envelope(sample, count);
    uint32_t elapsed_ms = (sample * 1000U) / SAMPLE_RATE;

    switch (kind) {
        case WAVE_CONTACT: base_frequency = 86U; break;
        case WAVE_CHECKING: base_frequency = 740U; break;
        case WAVE_CONFIRM: base_frequency = 980U; break;
        case WAVE_WARNING:
            base_frequency = elapsed_ms < 150U ? 520U : 390U;
            break;
        case WAVE_FAULT:
            base_frequency = elapsed_ms < 180U ? 105U : 72U;
            break;
        case WAVE_CRT_SYNC:
            base_frequency = 260U + (sample * 1850U) / count;
            break;
        default: break;
    }
    phase = (uint32_t)(((uint64_t)sample * base_frequency << 16U) /
        SAMPLE_RATE);
    value = (triangle(phase) * gain) / 32767;
    if (kind == WAVE_CONTACT || kind == WAVE_FAULT) {
        *noise_state ^= *noise_state << 13U;
        *noise_state ^= *noise_state >> 17U;
        *noise_state ^= *noise_state << 5U;
        value += ((int32_t)(*noise_state & 0xFFFFU) - 32768) *
            (elapsed_ms < 45U ? 2 : 1) / 5;
    }
    if (kind == WAVE_CHECKING && elapsed_ms > 75U) {
        value /= 3;
    }
    if (kind == WAVE_WARNING && elapsed_ms > 170U && elapsed_ms < 235U) {
        value = 0;
    }
    if (kind == WAVE_FAULT && ((elapsed_ms / 90U) & 1U) != 0U) {
        value /= 4;
    }
    return clamp_sample(value * 3 / 5);
}

static int write_wave(const char *path, WaveKind kind)
{
    FILE *file = fopen(path, "wb");
    uint32_t count = SAMPLE_RATE * duration_ms(kind) / 1000U;
    uint32_t data_size = count * 2U;
    uint32_t sample;
    uint32_t noise = 0xC7901978U + (uint32_t)kind;
    if (file == NULL) {
        return 0;
    }
    (void)fwrite("RIFF", 1U, 4U, file);
    write_u32(file, 36U + data_size);
    (void)fwrite("WAVEfmt ", 1U, 8U, file);
    write_u32(file, 16U);
    write_u16(file, 1U);
    write_u16(file, 1U);
    write_u32(file, SAMPLE_RATE);
    write_u32(file, SAMPLE_RATE * 2U);
    write_u16(file, 2U);
    write_u16(file, 16U);
    (void)fwrite("data", 1U, 4U, file);
    write_u32(file, data_size);
    for (sample = 0U; sample < count; ++sample) {
        write_u16(
            file,
            (uint16_t)generate_sample(kind, sample, count, &noise)
        );
    }
    if (fclose(file) != 0) {
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    static const char *const filenames[] = {
        "contact.wav", "checking.wav", "confirm_beep.wav",
        "warning.wav", "fault.wav", "crt_sync.wav"
    };
    char path[512];
    unsigned int index;
    if (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                      strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-audio-pack OUTPUT_DIRECTORY");
        return 0;
    }
    if (argc != 2) {
        (void)fprintf(stderr, "usage: c79crt-audio-pack OUTPUT_DIRECTORY\n");
        return 2;
    }
    for (index = 0U; index < sizeof(filenames) / sizeof(filenames[0]);
         ++index) {
        int written = snprintf(
            path, sizeof(path), "%s/%s", argv[1], filenames[index]
        );
        if (written < 0 || (size_t)written >= sizeof(path) ||
            !write_wave(path, (WaveKind)index)) {
            (void)fprintf(stderr, "failed to write %s\n", filenames[index]);
            return 1;
        }
    }
    (void)puts("WROTE project-original C79CRT semantic audio pack");
    return 0;
}
