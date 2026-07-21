#include "c79crt/crt.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "lab-crt.bmp";
    const C79CRTProfile *profile = c79crt_profile_demonstration();
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTCompositor *compositor = NULL;
    C79CRTStatus status = c79crt_screen_create(
        profile->columns, profile->rows, &screen
    );
    unsigned int frame;
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &compositor);
    }
    if (status == C79CRT_STATUS_OK) {
        (void)c79crt_screen_set_style(
            screen, C79CRT_COLOR_CRITICAL, C79CRT_COLOR_BACKGROUND, 0U
        );
        status = c79crt_screen_write(screen, "PHOSPHOR HISTORY", 0U);
    }
    for (frame = 0U; frame < 8U && status == C79CRT_STATUS_OK; ++frame) {
        status = c79crt_renderer_render(renderer, screen, 0);
        if (status == C79CRT_STATUS_OK) {
            status = c79crt_compositor_compose(
                compositor, c79crt_renderer_surface(renderer), 16U
            );
        }
        if (frame == 0U) {
            (void)c79crt_screen_clear(
                screen, C79CRT_COLOR_DEFAULT_TEXT,
                C79CRT_COLOR_BACKGROUND, frame
            );
        }
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_surface_write_bmp(
            c79crt_compositor_surface(compositor), path
        );
    }
    if (status == C79CRT_STATUS_OK) {
        (void)printf("wrote %s\n", path);
    }
    c79crt_compositor_destroy(compositor);
    c79crt_renderer_destroy(renderer);
    c79crt_screen_destroy(screen);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
