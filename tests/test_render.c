#include "c79crt/crt.h"
#include "c79crt/profile.h"
#include "c79crt/render.h"
#include "c79crt/screen.h"

#include <stdint.h>
#include <stdio.h>

static uint64_t hash_surface(const C79CRTSurface *surface)
{
    uint64_t hash = 1469598103934665603ULL;
    size_t index;
    size_t count = surface->width * surface->height;
    for (index = 0U; index < count; ++index) {
        hash ^= surface->pixels[index];
        hash *= 1099511628211ULL;
    }
    return hash;
}

static size_t count_bright_pixels(const C79CRTSurface *surface)
{
    size_t count = 0U;
    size_t index;
    size_t total = surface->width * surface->height;
    for (index = 0U; index < total; ++index) {
        uint32_t pixel = surface->pixels[index];
        unsigned int red = (pixel >> 16U) & 0xFFU;
        unsigned int green = (pixel >> 8U) & 0xFFU;
        unsigned int blue = pixel & 0xFFU;
        if (red + green + blue > 240U) {
            ++count;
        }
    }
    return count;
}

int main(void)
{
    const C79CRTProfile *profile = c79crt_profile_demonstration();
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTCompositor *compositor = NULL;
    uint64_t first_hash;
    uint64_t second_hash;
    size_t bright_pixels;
    C79CRTStatus status;

    status = c79crt_screen_create(
        profile->columns, profile->rows, &screen
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &compositor);
    }
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "FAIL: create render stack\n");
        c79crt_compositor_destroy(compositor);
        c79crt_renderer_destroy(renderer);
        c79crt_screen_destroy(screen);
        return 1;
    }

    (void)c79crt_screen_set_cursor(screen, 10U, 2U);
    (void)c79crt_screen_set_style(
        screen, C79CRT_COLOR_DEFAULT_TEXT, C79CRT_COLOR_BACKGROUND, 0U
    );
    (void)c79crt_screen_write(screen, "DETERMINISTIC CRT", 10U);
    (void)c79crt_renderer_render(renderer, screen, 1);
    c79crt_compositor_reset(compositor, 12345U);
    (void)c79crt_compositor_compose(
        compositor, c79crt_renderer_surface(renderer), 16U
    );
    first_hash = hash_surface(c79crt_compositor_surface(compositor));
    bright_pixels = count_bright_pixels(
        c79crt_compositor_surface(compositor)
    );

    c79crt_compositor_reset(compositor, 12345U);
    (void)c79crt_compositor_compose(
        compositor, c79crt_renderer_surface(renderer), 16U
    );
    second_hash = hash_surface(c79crt_compositor_surface(compositor));

    c79crt_compositor_destroy(compositor);
    c79crt_renderer_destroy(renderer);
    c79crt_screen_destroy(screen);

    if (first_hash == 0U || first_hash != second_hash ||
        bright_pixels < 100U) {
        (void)fprintf(
            stderr,
            "FAIL: deterministic compositing (bright=%u)\n",
            (unsigned int)bright_pixels
        );
        return 1;
    }
    (void)puts("PASS: deterministic software renderer and CRT compositor");
    return 0;
}
