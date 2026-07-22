#ifndef C79CRT_DEVICE_H
#define C79CRT_DEVICE_H

#include "c79crt/boot_scene.h"
#include "c79crt/device_types.h"
#include "c79crt/display.h"
#include "c79crt/status.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct C79CRTDevice C79CRTDevice;

enum {
    C79CRT_DEVICE_FLAG_HOST_CONNECTED = 1U << 0,
    C79CRT_DEVICE_FLAG_ENABLE_AUDIO = 1U << 1,
    C79CRT_DEVICE_FLAG_ENABLE_PIPE_V2 = 1U << 2,
    C79CRT_DEVICE_FLAG_FORWARD_INPUT = 1U << 3,
    C79CRT_DEVICE_FLAG_ENABLE_PIPE_V3 = 1U << 4
};

typedef struct {
    uint32_t struct_size;
    uint32_t api_version;
    uint32_t flags;
    uint32_t target_fps;
    uint32_t audio_volume;
    C79CRTBootSceneId boot_scene_id;
    const char *title;
    const char *profile_id;
    const char *pipe_v2_name;
    const char *pipe_v3_name;
} C79CRTDeviceConfig;

C79CRTStatus c79crt_device_create(
    const C79CRTDeviceConfig *config,
    C79CRTDevice **out_device
);
void c79crt_device_destroy(C79CRTDevice *device);
C79CRTStatus c79crt_device_tick(C79CRTDevice *device);
int c79crt_device_is_running(const C79CRTDevice *device);
void c79crt_device_request_close(C79CRTDevice *device);

C79CRTStatus c79crt_device_submit_text(
    C79CRTDevice *device,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
);
C79CRTStatus c79crt_device_submit_status(
    C79CRTDevice *device,
    const char *label,
    C79CRTSeverity severity
);
C79CRTStatus c79crt_device_submit_progress(
    C79CRTDevice *device,
    const char *label,
    uint32_t completed,
    uint32_t total
);
C79CRTStatus c79crt_device_submit_alert(
    C79CRTDevice *device,
    C79CRTSeverity severity,
    const char *text
);
C79CRTStatus c79crt_device_request_prompt(
    C79CRTDevice *device,
    const char *prompt
);
C79CRTStatus c79crt_device_poll_input_event(
    C79CRTDevice *device,
    C79CRTInputEvent *out_event,
    int *out_has_event
);
C79CRTStatus c79crt_device_reset_snapshot(C79CRTDevice *device);
C79CRTStatus c79crt_device_query_capabilities(
    const C79CRTDevice *device,
    C79CRTCapabilities *out_capabilities
);

#ifdef __cplusplus
}
#endif

#endif
