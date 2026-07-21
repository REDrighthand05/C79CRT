#ifndef C79CRT_PLUGIN_H
#define C79CRT_PLUGIN_H

#include "c79crt/profile.h"
#include "c79crt/status.h"
#include "c79crt/device_types.h"
#include "c79crt/boot_scene.h"
#include "c79crt/display.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_PLUGIN_ABI_V1 1U
#define C79CRT_PLUGIN_ABI_V2 2U
#define C79CRT_PLUGIN_ABI_VERSION C79CRT_PLUGIN_ABI_V1
#define C79CRT_PLUGIN_ABI_LATEST C79CRT_PLUGIN_ABI_V2

#if defined(_WIN32) && defined(C79CRT_PLUGIN_BUILD)
#define C79CRT_PLUGIN_EXPORT __declspec(dllexport)
#elif defined(_WIN32)
#define C79CRT_PLUGIN_EXPORT __declspec(dllimport)
#else
#define C79CRT_PLUGIN_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    C79CRT_PLUGIN_FLAG_HOST_CONNECTED = 1U << 0,
    C79CRT_PLUGIN_FLAG_ENABLE_AUDIO = 1U << 1,
    C79CRT_PLUGIN_FLAG_ENABLE_PIPE = 1U << 2,
    C79CRT_PLUGIN_FLAG_ENABLE_PIPE_V3 = 1U << 3,
    C79CRT_PLUGIN_FLAG_FORWARD_INPUT = 1U << 4
};

typedef void *C79CRTPluginHandle;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *title;
    const char *profile_id;
    uint32_t flags;
    uint32_t reserved;
} C79CRTPluginConfig;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *title;
    const char *profile_id;
    uint32_t flags;
    uint32_t target_fps;
    uint32_t audio_volume;
    C79CRTBootSceneId boot_scene_id;
    const char *pipe_name;
    const char *pipe_v3_name;
} C79CRTPluginConfigV2;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *plugin_id;
    const char *plugin_name;
    const char *plugin_version;
    const char *description;

    C79CRTStatus (*create)(
        const C79CRTPluginConfig *config,
        C79CRTPluginHandle *out_handle
    );
    C79CRTStatus (*tick)(C79CRTPluginHandle handle);
    C79CRTStatus (*submit_text)(
        C79CRTPluginHandle handle,
        C79CRTColor color,
        const char *text,
        uint16_t interval_ms
    );
    int (*is_running)(C79CRTPluginHandle handle);
    void (*request_close)(C79CRTPluginHandle handle);
    void (*destroy)(C79CRTPluginHandle handle);
} C79CRTPluginApi;

/* ABI v2 keeps the complete v1 table as its binary prefix. */
typedef struct {
    C79CRTPluginApi v1;
    C79CRTStatus (*create_v2)(
        const C79CRTPluginConfigV2 *config,
        C79CRTPluginHandle *out_handle
    );
    C79CRTStatus (*submit_status)(
        C79CRTPluginHandle handle,
        const char *label,
        C79CRTSeverity severity
    );
    C79CRTStatus (*submit_progress)(
        C79CRTPluginHandle handle,
        const char *label,
        uint32_t completed,
        uint32_t total
    );
    C79CRTStatus (*submit_alert)(
        C79CRTPluginHandle handle,
        C79CRTSeverity severity,
        const char *text
    );
    C79CRTStatus (*request_prompt)(
        C79CRTPluginHandle handle,
        const char *prompt
    );
    C79CRTStatus (*poll_input_event)(
        C79CRTPluginHandle handle,
        C79CRTInputEvent *out_event,
        int *out_has_event
    );
    C79CRTStatus (*reset_snapshot)(C79CRTPluginHandle handle);
    C79CRTStatus (*query_capabilities)(
        C79CRTPluginHandle handle,
        C79CRTCapabilities *out_capabilities
    );
} C79CRTPluginApiV2;

typedef const C79CRTPluginApi *(*C79CRTPluginGetApiFn)(
    uint32_t requested_abi_version
);

C79CRT_PLUGIN_EXPORT const C79CRTPluginApi *c79crt_plugin_get_api(
    uint32_t requested_abi_version
);

#ifdef __cplusplus
}
#endif

#endif
