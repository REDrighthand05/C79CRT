#ifndef C79CRT_ADAPTER_H
#define C79CRT_ADAPTER_H

#include "c79crt/boot_scene.h"
#include "c79crt/status.h"

typedef enum {
    C79CRT_EVENT_CORE_INITIALIZED = 1,
    C79CRT_EVENT_MODULE_LOADED,
    C79CRT_EVENT_MODULE_FAILED,
    C79CRT_EVENT_TASK_CREATED,
    C79CRT_EVENT_TASK_PROGRESS,
    C79CRT_EVENT_TASK_FAILED,
    C79CRT_EVENT_RESOURCE_STATUS
} C79CRTEventType;

typedef struct {
    C79CRTEventType type;
    const char *name;
    const char *detail;
    unsigned int value;
} C79CRTEvent;

C79CRTStatus c79crt_adapter_enqueue_boot(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
);
C79CRTStatus c79crt_adapter_enqueue_boot_scene(
    C79CRTDisplay *display,
    const C79CRTBootReport *report,
    C79CRTBootSceneId scene_id
);
C79CRTStatus c79crt_adapter_emit_event(
    C79CRTDisplay *display,
    const C79CRTEvent *event
);

#endif
