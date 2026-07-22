#include "c79crt/render.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "lab-render.bmp";
    const C79CRTProfile *profile = c79crt_profile_clean();
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTStatus status = c79crt_screen_create(
        profile->columns, profile->rows, &screen
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        (void)c79crt_screen_set_style(
            screen, C79CRT_COLOR_SUCCESS, C79CRT_COLOR_BACKGROUND, 0U
        );
        status = c79crt_screen_write(screen, "CLEAN SOFTWARE FRAME", 0U);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_render(renderer, screen, 0);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_surface_write_bmp(
            c79crt_renderer_surface(renderer), path
        );
    }
    if (status == C79CRT_STATUS_OK) {
        (void)printf("wrote %s\n", path);
    }
    c79crt_renderer_destroy(renderer);
    c79crt_screen_destroy(screen);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
