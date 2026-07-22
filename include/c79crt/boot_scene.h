#ifndef C79CRT_BOOT_SCENE_H
#define C79CRT_BOOT_SCENE_H

#include "c79crt/display.h"
#include "c79crt/status.h"

typedef struct {
    int memory_ok;
    int runtime_ok;
    int renderer_ok;
    int compositor_ok;
    int shell_ok;
    int host_connected;
} C79CRTBootReport;

typedef enum {
    C79CRT_BOOT_SCENE_C79 = 0,
    C79CRT_BOOT_SCENE_REFERENCE
} C79CRTBootSceneId;

C79CRTStatus c79crt_boot_scene_enqueue(
    C79CRTDisplay *display,
    const C79CRTBootReport *report,
    C79CRTBootSceneId scene_id
);

#endif
