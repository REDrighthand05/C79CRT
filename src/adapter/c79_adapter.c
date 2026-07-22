#include "c79crt/adapter.h"

#include <stdio.h>

C79CRTStatus c79crt_adapter_enqueue_boot(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
)
{
    return c79crt_adapter_enqueue_boot_scene(
        display, report, C79CRT_BOOT_SCENE_C79
    );
}

C79CRTStatus c79crt_adapter_enqueue_boot_scene(
    C79CRTDisplay *display,
    const C79CRTBootReport *report,
    C79CRTBootSceneId scene_id
)
{
    return c79crt_boot_scene_enqueue(display, report, scene_id);
}

C79CRTStatus c79crt_adapter_emit_event(
    C79CRTDisplay *display,
    const C79CRTEvent *event
)
{
    char line[220];
    int written;
    C79CRTColor color = C79CRT_COLOR_DEFAULT_TEXT;
    C79CRTStatus status;

    if (display == NULL || event == NULL || event->name == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    switch (event->type) {
        case C79CRT_EVENT_CORE_INITIALIZED:
        case C79CRT_EVENT_MODULE_LOADED:
            color = C79CRT_COLOR_SUCCESS;
            break;
        case C79CRT_EVENT_MODULE_FAILED:
        case C79CRT_EVENT_TASK_FAILED:
            color = C79CRT_COLOR_ERROR;
            break;
        case C79CRT_EVENT_TASK_PROGRESS:
        case C79CRT_EVENT_RESOURCE_STATUS:
            color = C79CRT_COLOR_DIM_TEXT;
            break;
        case C79CRT_EVENT_TASK_CREATED:
            break;
        default:
            return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (event->value != 0U) {
        written = snprintf(
            line, sizeof(line), "%s: %s %u%%",
            event->name,
            event->detail != NULL ? event->detail : "",
            event->value
        );
    } else {
        written = snprintf(
            line, sizeof(line), "%s: %s",
            event->name,
            event->detail != NULL ? event->detail : ""
        );
    }
    if (written < 0 || (size_t)written >= sizeof(line)) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    status = c79crt_display_set_style(
        display, color, C79CRT_COLOR_BACKGROUND, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, line);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(display);
    }
    return status;
}
