#ifndef C79CRT_PLUGIN_H
#define C79CRT_PLUGIN_H

#include "c79crt/profile.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_PLUGIN_ABI_VERSION 1U

#if defined(_WIN32) && defined(C79CRT_PLUGIN_BUILD)
#define C79CRT_PLUGIN_EXPORT __declspec(dllexport)
#elif defined(_WIN32)
#define C79CRT_PLUGIN_EXPORT __declspec(dllimport)
#else
#define C79CRT_PLUGIN_EXPORT
#endif

enum {
    C79CRT_PLUGIN_FLAG_HOST_CONNECTED = 1U << 0,
    C79CRT_PLUGIN_FLAG_ENABLE_AUDIO = 1U << 1,
    C79CRT_PLUGIN_FLAG_ENABLE_PIPE = 1U << 2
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

typedef const C79CRTPluginApi *(*C79CRTPluginGetApiFn)(
    uint32_t requested_abi_version
);

C79CRT_PLUGIN_EXPORT const C79CRTPluginApi *c79crt_plugin_get_api(
    uint32_t requested_abi_version
);

#endif
