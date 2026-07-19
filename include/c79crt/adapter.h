#ifndef C79CRT_ADAPTER_H
#define C79CRT_ADAPTER_H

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
C79CRTStatus c79crt_adapter_emit_event(
    C79CRTDisplay *display,
    const C79CRTEvent *event
);

#endif
