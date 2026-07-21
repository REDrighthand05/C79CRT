#include "c79crt/crt.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct C79CRTCompositor {
    const C79CRTProfile *profile;
    C79CRTSurface final_surface;
    uint32_t *history;
    uint8_t *attenuation;
    uint8_t decay_table[256];
    uint8_t spread_table[256];
    uint32_t random_state;
    uint32_t desync_remaining_ms;
    uint64_t frame_index;
};

static uint32_t next_random(C79CRTCompositor *compositor)
{
    uint32_t value = compositor->random_state;
    value ^= value << 13U;
    value ^= value >> 17U;
    value ^= value << 5U;
    compositor->random_state = value != 0U ? value : 0xA341316CU;
    return compositor->random_state;
}

/*
 * Scale an 8-bit channel by an 8-bit factor without an integer division in
 * the per-pixel hot path.  The bias keeps the result visually equivalent to
 * rounded value * factor / 255 for the complete 0..255 input range.
 */
static unsigned int scale_u8(unsigned int value, unsigned int factor)
{
    unsigned int product = value * factor + 128U;
    return (product + (product >> 8U)) >> 8U;
}

static int clamp_channel(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return value;
}

static uint32_t history_update(
    uint32_t current,
    uint32_t previous,
    const uint8_t decay_table[256]
)
{
    unsigned int current_r = (current >> 16U) & 0xFFU;
    unsigned int current_g = (current >> 8U) & 0xFFU;
    unsigned int current_b = current & 0xFFU;
    unsigned int previous_r = (previous >> 16U) & 0xFFU;
    unsigned int previous_g = (previous >> 8U) & 0xFFU;
    unsigned int previous_b = previous & 0xFFU;
    unsigned int previous_decay_r = decay_table[previous_r];
    unsigned int previous_decay_g = decay_table[previous_g];
    unsigned int previous_decay_b = decay_table[previous_b];
    unsigned int red = current_r > previous_decay_r ?
        current_r : previous_decay_r;
    unsigned int green = current_g > previous_decay_g ?
        current_g : previous_decay_g;
    unsigned int blue = current_b > previous_decay_b ?
        current_b : previous_decay_b;
    return (red << 16U) | (green << 8U) | blue;
}

static uint8_t vignette_at(
    size_t x,
    size_t y,
    size_t width,
    size_t height,
    uint8_t strength
)
{
    size_t center_x = width / 2U;
    size_t center_y = height / 2U;
    size_t dx = x > center_x ? x - center_x : center_x - x;
    size_t dy = y > center_y ? y - center_y : center_y - y;
    unsigned int nx = center_x > 0U ?
        (unsigned int)(dx * 255U / center_x) : 0U;
    unsigned int ny = center_y > 0U ?
        (unsigned int)(dy * 255U / center_y) : 0U;
    unsigned int edge = nx > ny ? nx : ny;
    unsigned int loss = edge * edge * strength / (255U * 255U);
    return (uint8_t)(255U - (loss > 255U ? 255U : loss));
}

C79CRTStatus c79crt_compositor_create(
    const C79CRTProfile *profile,
    C79CRTCompositor **out_compositor
)
{
    C79CRTCompositor *compositor;
    size_t count;
    size_t x;
    size_t y;
    unsigned int value;
    C79CRTStatus status;

    if (out_compositor == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_compositor = NULL;
    status = c79crt_profile_validate(profile);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    compositor = (C79CRTCompositor *)calloc(1U, sizeof(*compositor));
    if (compositor == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    compositor->profile = profile;
    status = c79crt_surface_create(
        profile->logical_width,
        profile->logical_height,
        &compositor->final_surface
    );
    if (status != C79CRT_STATUS_OK) {
        free(compositor);
        return status;
    }
    count = profile->logical_width * profile->logical_height;
    compositor->history = (uint32_t *)calloc(count, sizeof(uint32_t));
    compositor->attenuation = (uint8_t *)malloc(count);
    if (compositor->history == NULL || compositor->attenuation == NULL) {
        free(compositor->history);
        free(compositor->attenuation);
        c79crt_surface_destroy(&compositor->final_surface);
        free(compositor);
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    for (value = 0U; value < 256U; ++value) {
        compositor->decay_table[value] = (uint8_t)(
            value * profile->phosphor_decay / 255U
        );
        compositor->spread_table[value] = (uint8_t)(
            value * profile->horizontal_spread / 255U
        );
    }
    for (y = 0U; y < profile->logical_height; ++y) {
        for (x = 0U; x < profile->logical_width; ++x) {
            unsigned int attenuation = vignette_at(
                x, y,
                profile->logical_width,
                profile->logical_height,
                profile->vignette_strength
            );
            if ((y & 1U) != 0U) {
                attenuation = attenuation *
                    (255U - profile->scanline_strength) / 255U;
            }
            compositor->attenuation[y * profile->logical_width + x] =
                (uint8_t)attenuation;
        }
    }
    c79crt_compositor_reset(compositor, 0xC7901978U);
    *out_compositor = compositor;
    return C79CRT_STATUS_OK;
}

void c79crt_compositor_destroy(C79CRTCompositor *compositor)
{
    if (compositor != NULL) {
        free(compositor->history);
        free(compositor->attenuation);
        c79crt_surface_destroy(&compositor->final_surface);
        free(compositor);
    }
}

void c79crt_compositor_reset(
    C79CRTCompositor *compositor,
    uint32_t random_seed
)
{
    size_t count;
    if (compositor == NULL) {
        return;
    }
    count = compositor->profile->logical_width *
        compositor->profile->logical_height;
    memset(compositor->history, 0, count * sizeof(*compositor->history));
    c79crt_surface_clear(
        &compositor->final_surface,
        compositor->profile->palette[C79CRT_COLOR_BACKGROUND]
    );
    compositor->random_state = random_seed != 0U ?
        random_seed : 0xC7901978U;
    compositor->desync_remaining_ms = 0U;
    compositor->frame_index = 0U;
}

void c79crt_compositor_trigger_desync(
    C79CRTCompositor *compositor,
    uint32_t duration_ms
)
{
    if (compositor != NULL &&
        duration_ms > compositor->desync_remaining_ms) {
        compositor->desync_remaining_ms = duration_ms;
    }
}

C79CRTStatus c79crt_compositor_compose(
    C79CRTCompositor *compositor,
    const C79CRTSurface *clean,
    uint32_t delta_ms
)
{
    size_t count;
    size_t index;
    size_t x;
    size_t y;
    size_t width;
    size_t height;
    uint8_t spread;

    if (compositor == NULL || clean == NULL || clean->pixels == NULL ||
        clean->width != compositor->profile->logical_width ||
        clean->height != compositor->profile->logical_height) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    width = clean->width;
    height = clean->height;
    count = width * height;
    for (index = 0U; index < count; ++index) {
        compositor->history[index] = history_update(
            clean->pixels[index],
            compositor->history[index],
            compositor->decay_table
        );
    }

    if (compositor->profile->horizontal_spread == 0U &&
        compositor->profile->scanline_strength == 0U &&
        compositor->profile->noise_strength == 0U &&
        compositor->profile->vignette_strength == 0U &&
        compositor->desync_remaining_ms == 0U) {
        memcpy(
            compositor->final_surface.pixels,
            compositor->history,
            count * sizeof(*compositor->history)
        );
        ++compositor->frame_index;
        return C79CRT_STATUS_OK;
    }

    spread = compositor->profile->horizontal_spread;
    for (y = 0U; y < height; ++y) {
        int line_shift = 0;
        if (compositor->desync_remaining_ms > 0U &&
            ((y / 18U + compositor->frame_index / 3U) % 7U) == 0U) {
            line_shift = (int)(next_random(compositor) % 9U) - 4;
        }

        for (x = 0U; x < width; ++x) {
            int shifted_x = (int)x + line_shift;
            size_t source_x;
            uint32_t base;
            unsigned int red;
            unsigned int green;
            unsigned int blue;
            uint32_t glow;
            unsigned int glow_red;
            unsigned int glow_green;
            unsigned int glow_blue;
            unsigned int vignette;
            int noise = 0;

            if (shifted_x < 0) {
                source_x = 0U;
            } else if ((size_t)shifted_x >= width) {
                source_x = width - 1U;
            } else {
                source_x = (size_t)shifted_x;
            }
            base = compositor->history[y * width + source_x];
            red = (base >> 16U) & 0xFFU;
            green = (base >> 8U) & 0xFFU;
            blue = base & 0xFFU;
            /*
             * Phosphor colours are semantic palette colours, so neighbouring
             * lit pixels normally share the same hue.  Selecting the strongest
             * packed neighbour avoids twelve channel comparisons per pixel
             * while retaining the intended one-pixel halo.
             */
            if (spread > 0U) {
                uint32_t left = compositor->history[
                    y * width + (source_x > 0U ? source_x - 1U : source_x)
                ];
                uint32_t right = compositor->history[
                    y * width +
                    (source_x + 1U < width ? source_x + 1U : source_x)
                ];
                /* Horizontal spread models the one-pixel phosphor halo. */
                glow = left > right ? left : right;
                glow_red = (glow >> 16U) & 0xFFU;
                glow_green = (glow >> 8U) & 0xFFU;
                glow_blue = glow & 0xFFU;
                red = (unsigned int)clamp_channel(
                    (int)red + compositor->spread_table[glow_red]
                );
                green = (unsigned int)clamp_channel(
                    (int)green + compositor->spread_table[glow_green]
                );
                blue = (unsigned int)clamp_channel(
                    (int)blue + compositor->spread_table[glow_blue]
                );
            }

            vignette = compositor->attenuation[y * width + x];
            red = scale_u8(red, vignette);
            green = scale_u8(green, vignette);
            blue = scale_u8(blue, vignette);

            if (compositor->profile->noise_strength > 0U) {
                unsigned int span =
                    (unsigned int)compositor->profile->noise_strength * 2U + 1U;
                unsigned int random_byte = next_random(compositor) >> 24U;
                noise = (int)((random_byte * span) >> 8U) -
                    (int)compositor->profile->noise_strength;
            }
            red = (unsigned int)clamp_channel((int)red + noise);
            green = (unsigned int)clamp_channel((int)green + noise);
            blue = (unsigned int)clamp_channel((int)blue + noise);
            compositor->final_surface.pixels[y * width + x] =
                (red << 16U) | (green << 8U) | blue;
        }
    }

    if (delta_ms >= compositor->desync_remaining_ms) {
        compositor->desync_remaining_ms = 0U;
    } else {
        compositor->desync_remaining_ms -= delta_ms;
    }
    ++compositor->frame_index;
    return C79CRT_STATUS_OK;
}

const C79CRTSurface *c79crt_compositor_surface(
    const C79CRTCompositor *compositor
)
{
    return compositor != NULL ? &compositor->final_surface : NULL;
}
