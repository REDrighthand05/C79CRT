#include "c79crt/boot_scene.h"

#include "boot_scene_internal.h"

C79CRTStatus c79crt_boot_scene_enqueue(
    C79CRTDisplay *display,
    const C79CRTBootReport *report,
    C79CRTBootSceneId scene_id
)
{
    if (display == NULL || report == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    switch (scene_id) {
        case C79CRT_BOOT_SCENE_C79:
            return c79crt_exidy_boot_scene_enqueue_c79(display, report);
        case C79CRT_BOOT_SCENE_REFERENCE:
            return c79crt_exidy_boot_scene_enqueue_reference(display, report);
        default:
            return C79CRT_STATUS_INVALID_ARGUMENT;
    }
}
