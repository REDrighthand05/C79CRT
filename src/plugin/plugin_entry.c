#include "c79crt/plugin.h"

#include "c79crt/app.h"

static C79CRTStatus plugin_create(
    const C79CRTPluginConfig *config,
    C79CRTPluginHandle *out_handle
)
{
    C79CRTAppConfig app_config;
    C79CRTApp *app = NULL;
    C79CRTStatus status;

    if (config == NULL || out_handle == NULL ||
        config->struct_size < sizeof(C79CRTPluginConfig)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_handle = NULL;
    if (config->abi_version != C79CRT_PLUGIN_ABI_VERSION) {
        return C79CRT_STATUS_ABI_MISMATCH;
    }

    app_config.title = config->title;
    app_config.profile_id = config->profile_id;
    app_config.host_connected =
        (config->flags & C79CRT_PLUGIN_FLAG_HOST_CONNECTED) != 0U;
    app_config.enable_audio =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_AUDIO) != 0U;
    app_config.enable_pipe =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_PIPE) != 0U;
    app_config.pipe_name = NULL;
    status = c79crt_app_create(&app_config, &app);
    if (status == C79CRT_STATUS_OK) {
        *out_handle = (C79CRTPluginHandle)app;
    }
    return status;
}

static C79CRTStatus plugin_tick(C79CRTPluginHandle handle)
{
    return c79crt_app_tick((C79CRTApp *)handle);
}

static C79CRTStatus plugin_submit_text(
    C79CRTPluginHandle handle,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
)
{
    return c79crt_app_submit_text(
        (C79CRTApp *)handle, color, text, interval_ms
    );
}

static int plugin_is_running(C79CRTPluginHandle handle)
{
    return c79crt_app_is_running((const C79CRTApp *)handle);
}

static void plugin_request_close(C79CRTPluginHandle handle)
{
    c79crt_app_request_close((C79CRTApp *)handle);
}

static void plugin_destroy(C79CRTPluginHandle handle)
{
    c79crt_app_destroy((C79CRTApp *)handle);
}

static const C79CRTPluginApi plugin_api = {
    sizeof(C79CRTPluginApi),
    C79CRT_PLUGIN_ABI_VERSION,
    "com.redrighthand05.c79crt",
    "C79 CRT Terminal Frontend",
    "1.0.0",
    "Win32 C11 semantic CRT terminal with a stable host ABI",
    plugin_create,
    plugin_tick,
    plugin_submit_text,
    plugin_is_running,
    plugin_request_close,
    plugin_destroy
};

C79CRT_PLUGIN_EXPORT const C79CRTPluginApi *c79crt_plugin_get_api(
    uint32_t requested_abi_version
)
{
    return requested_abi_version == C79CRT_PLUGIN_ABI_VERSION ?
        &plugin_api : NULL;
}
