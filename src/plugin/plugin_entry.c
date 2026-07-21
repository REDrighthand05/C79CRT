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
    app_config.boot_scene_id = C79CRT_BOOT_SCENE_C79;
    app_config.host_connected =
        (config->flags & C79CRT_PLUGIN_FLAG_HOST_CONNECTED) != 0U;
    app_config.enable_audio =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_AUDIO) != 0U;
    app_config.enable_pipe =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_PIPE) != 0U;
    app_config.pipe_name = NULL;
    app_config.enable_pipe_v3 = 0;
    app_config.pipe_v3_name = NULL;
    app_config.forward_input = 0;
    app_config.target_fps = 60U;
    app_config.audio_volume = 100U;
    status = c79crt_app_create(&app_config, &app);
    if (status == C79CRT_STATUS_OK) {
        *out_handle = (C79CRTPluginHandle)app;
    }
    return status;
}

static C79CRTStatus plugin_create_v2(
    const C79CRTPluginConfigV2 *config,
    C79CRTPluginHandle *out_handle
)
{
    C79CRTAppConfig app_config;
    C79CRTApp *app = NULL;
    C79CRTStatus status;
    if (config == NULL || out_handle == NULL ||
        config->struct_size < sizeof(C79CRTPluginConfigV2)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_handle = NULL;
    if (config->abi_version != C79CRT_PLUGIN_ABI_V2 ||
        (config->target_fps != 0U && config->target_fps != 60U &&
         config->target_fps != 75U) || config->audio_volume > 100U) {
        return C79CRT_STATUS_ABI_MISMATCH;
    }
    app_config.title = config->title;
    app_config.profile_id = config->profile_id;
    app_config.boot_scene_id = config->boot_scene_id;
    app_config.host_connected =
        (config->flags & C79CRT_PLUGIN_FLAG_HOST_CONNECTED) != 0U;
    app_config.enable_audio =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_AUDIO) != 0U;
    app_config.enable_pipe =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_PIPE) != 0U;
    app_config.pipe_name = config->pipe_name;
    app_config.enable_pipe_v3 =
        (config->flags & C79CRT_PLUGIN_FLAG_ENABLE_PIPE_V3) != 0U;
    app_config.pipe_v3_name = config->pipe_v3_name;
    app_config.forward_input =
        (config->flags & C79CRT_PLUGIN_FLAG_FORWARD_INPUT) != 0U ||
        app_config.enable_pipe_v3;
    app_config.target_fps = config->target_fps;
    app_config.audio_volume = config->audio_volume;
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

static C79CRTStatus plugin_submit_status(
    C79CRTPluginHandle handle,
    const char *label,
    C79CRTSeverity severity
)
{
    return c79crt_app_submit_status((C79CRTApp *)handle, label, severity);
}

static C79CRTStatus plugin_submit_progress(
    C79CRTPluginHandle handle,
    const char *label,
    uint32_t completed,
    uint32_t total
)
{
    return c79crt_app_submit_progress(
        (C79CRTApp *)handle, label, completed, total
    );
}

static C79CRTStatus plugin_submit_alert(
    C79CRTPluginHandle handle,
    C79CRTSeverity severity,
    const char *text
)
{
    return c79crt_app_submit_alert(
        (C79CRTApp *)handle, severity, text
    );
}

static C79CRTStatus plugin_request_prompt(
    C79CRTPluginHandle handle,
    const char *prompt
)
{
    return c79crt_app_request_prompt((C79CRTApp *)handle, prompt);
}

static C79CRTStatus plugin_poll_input_event(
    C79CRTPluginHandle handle,
    C79CRTInputEvent *out_event,
    int *out_has_event
)
{
    return c79crt_app_poll_input_event(
        (C79CRTApp *)handle, out_event, out_has_event
    );
}

static C79CRTStatus plugin_reset_snapshot(C79CRTPluginHandle handle)
{
    return c79crt_app_reset_snapshot((C79CRTApp *)handle);
}

static C79CRTStatus plugin_query_capabilities(
    C79CRTPluginHandle handle,
    C79CRTCapabilities *out_capabilities
)
{
    return c79crt_app_query_capabilities(
        (const C79CRTApp *)handle, out_capabilities
    );
}

static const C79CRTPluginApi plugin_api = {
    sizeof(C79CRTPluginApi),
    C79CRT_PLUGIN_ABI_VERSION,
    "com.redrighthand05.c79crt",
    "C79 CRT Terminal Frontend",
    "2.0.0-authentic",
    "Win32 C11 semantic CRT terminal with a stable host ABI",
    plugin_create,
    plugin_tick,
    plugin_submit_text,
    plugin_is_running,
    plugin_request_close,
    plugin_destroy
};

static const C79CRTPluginApiV2 plugin_api_v2 = {
    {
        sizeof(C79CRTPluginApiV2),
        C79CRT_PLUGIN_ABI_V2,
        "com.redrighthand05.c79crt",
        "C79 CRT Terminal Frontend",
        "2.0.0-authentic",
        "Semantic CRT terminal; ABI v2 preserves the complete v1 prefix",
        plugin_create,
        plugin_tick,
        plugin_submit_text,
        plugin_is_running,
        plugin_request_close,
        plugin_destroy
    },
    plugin_create_v2,
    plugin_submit_status,
    plugin_submit_progress,
    plugin_submit_alert,
    plugin_request_prompt,
    plugin_poll_input_event,
    plugin_reset_snapshot,
    plugin_query_capabilities
};

C79CRT_PLUGIN_EXPORT const C79CRTPluginApi *c79crt_plugin_get_api(
    uint32_t requested_abi_version
)
{
    if (requested_abi_version == C79CRT_PLUGIN_ABI_V1) {
        return &plugin_api;
    }
    if (requested_abi_version == C79CRT_PLUGIN_ABI_V2) {
        return &plugin_api_v2.v1;
    }
    return NULL;
}
