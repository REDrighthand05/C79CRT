#include "c79crt/device.h"

#include "c79crt/app.h"

#include <stddef.h>
#include <stdlib.h>

struct C79CRTDevice {
    C79CRTApp *app;
};

static C79CRTStatus validate_config(const C79CRTDeviceConfig *config)
{
    if (config == NULL ||
        config->struct_size < sizeof(C79CRTDeviceConfig)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (config->api_version != C79CRT_DEVICE_API_VERSION) {
        return C79CRT_STATUS_ABI_MISMATCH;
    }
    if (config->target_fps != 0U && config->target_fps != 60U &&
        config->target_fps != 75U) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (config->audio_volume > 100U) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_device_create(
    const C79CRTDeviceConfig *config,
    C79CRTDevice **out_device
)
{
    C79CRTDevice *device;
    C79CRTAppConfig app_config;
    C79CRTStatus status;

    if (out_device == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_device = NULL;
    status = validate_config(config);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    device = (C79CRTDevice *)calloc(1U, sizeof(*device));
    if (device == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    app_config.title = config->title;
    app_config.profile_id = config->profile_id;
    app_config.boot_scene_id = config->boot_scene_id;
    app_config.host_connected =
        (config->flags & C79CRT_DEVICE_FLAG_HOST_CONNECTED) != 0U;
    app_config.enable_audio =
        (config->flags & C79CRT_DEVICE_FLAG_ENABLE_AUDIO) != 0U;
    app_config.enable_pipe =
        (config->flags & C79CRT_DEVICE_FLAG_ENABLE_PIPE_V2) != 0U;
    app_config.pipe_name = config->pipe_v2_name;
    app_config.enable_pipe_v3 =
        (config->flags & C79CRT_DEVICE_FLAG_ENABLE_PIPE_V3) != 0U;
    app_config.pipe_v3_name = config->pipe_v3_name;
    app_config.forward_input =
        (config->flags & C79CRT_DEVICE_FLAG_FORWARD_INPUT) != 0U;
    app_config.target_fps = config->target_fps;
    app_config.audio_volume = config->audio_volume;
    status = c79crt_app_create(&app_config, &device->app);
    if (status != C79CRT_STATUS_OK) {
        free(device);
        return status;
    }
    *out_device = device;
    return C79CRT_STATUS_OK;
}

void c79crt_device_destroy(C79CRTDevice *device)
{
    if (device != NULL) {
        c79crt_app_destroy(device->app);
        free(device);
    }
}

C79CRTStatus c79crt_device_tick(C79CRTDevice *device)
{
    return device != NULL ? c79crt_app_tick(device->app) :
        C79CRT_STATUS_INVALID_ARGUMENT;
}

int c79crt_device_is_running(const C79CRTDevice *device)
{
    return device != NULL ? c79crt_app_is_running(device->app) : 0;
}

void c79crt_device_request_close(C79CRTDevice *device)
{
    if (device != NULL) {
        c79crt_app_request_close(device->app);
    }
}

C79CRTStatus c79crt_device_submit_text(
    C79CRTDevice *device,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
)
{
    return device != NULL ? c79crt_app_submit_text(
        device->app, color, text, interval_ms
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_submit_status(
    C79CRTDevice *device,
    const char *label,
    C79CRTSeverity severity
)
{
    return device != NULL ? c79crt_app_submit_status(
        device->app, label, severity
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_submit_progress(
    C79CRTDevice *device,
    const char *label,
    uint32_t completed,
    uint32_t total
)
{
    return device != NULL ? c79crt_app_submit_progress(
        device->app, label, completed, total
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_submit_alert(
    C79CRTDevice *device,
    C79CRTSeverity severity,
    const char *text
)
{
    return device != NULL ? c79crt_app_submit_alert(
        device->app, severity, text
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_request_prompt(
    C79CRTDevice *device,
    const char *prompt
)
{
    return device != NULL ? c79crt_app_request_prompt(
        device->app, prompt
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_poll_input_event(
    C79CRTDevice *device,
    C79CRTInputEvent *out_event,
    int *out_has_event
)
{
    return device != NULL ? c79crt_app_poll_input_event(
        device->app, out_event, out_has_event
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_reset_snapshot(C79CRTDevice *device)
{
    return device != NULL ? c79crt_app_reset_snapshot(device->app) :
        C79CRT_STATUS_INVALID_ARGUMENT;
}

C79CRTStatus c79crt_device_query_capabilities(
    const C79CRTDevice *device,
    C79CRTCapabilities *out_capabilities
)
{
    return device != NULL ? c79crt_app_query_capabilities(
        device->app, out_capabilities
    ) : C79CRT_STATUS_INVALID_ARGUMENT;
}
