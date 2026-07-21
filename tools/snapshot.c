#include "c79crt/adapter.h"
#include "c79crt/crt.h"
#include "c79crt/display.h"
#include "c79crt/render.h"
#include "c79crt/status.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const C79CRTProfile *profile = c79crt_profile_demonstration();
    const char *path = "c79crt-preview.bmp";
    C79CRTBootSceneId scene_id = C79CRT_BOOT_SCENE_C79;
    C79CRTDisplay *display = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTCompositor *compositor = NULL;
    C79CRTBootReport report = {1, 1, 1, 1, 1, 0};
    C79CRTStatus status;
    uint64_t now_ms = 0U;
    unsigned int frames;
    int raw_frame = 0;
    int index;

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--help") == 0 ||
            strcmp(argv[index], "-h") == 0) {
            (void)puts(
                "usage: c79crt-snapshot [--profile NAME] [--reference] "
                "[--raw] [--output FILE]"
            );
            return 0;
        } else if (strcmp(argv[index], "--profile") == 0 &&
                   index + 1 < argc) {
            profile = c79crt_profile_find(argv[++index]);
            if (profile == NULL) {
                (void)fputs("unknown profile\n", stderr);
                return 2;
            }
        } else if (strcmp(argv[index], "--reference") == 0) {
            scene_id = C79CRT_BOOT_SCENE_REFERENCE;
        } else if (strcmp(argv[index], "--raw") == 0) {
            raw_frame = 1;
        } else if (strcmp(argv[index], "--output") == 0 &&
                   index + 1 < argc) {
            path = argv[++index];
        } else {
            (void)fputs(
                "usage: c79crt-snapshot [--profile NAME] [--reference] "
                "[--raw] [--output FILE]\n",
                stderr
            );
            return 2;
        }
    }

    status = c79crt_display_create(profile, &display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &compositor);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_adapter_enqueue_boot_scene(
            display, &report, scene_id
        );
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
    for (frames = 0U; status == C79CRT_STATUS_OK && !raw_frame &&
         frames < 8U; ++frames) {
        status = c79crt_compositor_compose(
            compositor, c79crt_renderer_surface(renderer), 16U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_surface_write_bmp(
            raw_frame ? c79crt_renderer_surface(renderer) :
                c79crt_compositor_surface(compositor),
            path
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
