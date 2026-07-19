#include "c79crt/adapter.h"
#include "c79crt/crt.h"
#include "c79crt/display.h"
#include "c79crt/render.h"
#include "c79crt/status.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    const C79CRTProfile *profile = c79crt_profile_exidy();
    const char *path = argc > 1 ? argv[1] : "c79crt-preview.bmp";
    C79CRTDisplay *display = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTCompositor *compositor = NULL;
    C79CRTBootReport report = {1, 1, 1, 1, 1, 0};
    C79CRTStatus status;
    uint64_t now_ms = 0U;
    unsigned int frames;

    status = c79crt_display_create(profile, &display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &compositor);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_adapter_enqueue_boot(display, &report);
    }
    while (status == C79CRT_STATUS_OK &&
           !c79crt_display_is_idle(display)) {
        now_ms += 250U;
        status = c79crt_display_update(display, 250U, now_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_render(
            renderer, c79crt_display_screen(display), 1
        );
    }
    for (frames = 0U; status == C79CRT_STATUS_OK && frames < 8U; ++frames) {
        status = c79crt_compositor_compose(
            compositor, c79crt_renderer_surface(renderer), 16U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_surface_write_bmp(
            c79crt_compositor_surface(compositor), path
        );
    }

    c79crt_compositor_destroy(compositor);
    c79crt_renderer_destroy(renderer);
    c79crt_display_destroy(display);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(
            stderr, "snapshot failed: %s\n", c79crt_status_string(status)
        );
        return 1;
    }
    (void)printf("WROTE %s\n", path);
    return 0;
}
