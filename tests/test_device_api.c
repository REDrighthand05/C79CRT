#include "c79crt/device.h"

#include <stdio.h>
#include <string.h>

static int require(int condition, const char *message)
{
    if (!condition) {
        (void)fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

int main(void)
{
    C79CRTDeviceConfig config;
    C79CRTDevice *device = NULL;
    C79CRTCapabilities capabilities;
    C79CRTInputEvent event;
    int has_event = 0;
    int passed = 1;
    memset(&config, 0, sizeof(config));
    config.struct_size = sizeof(config);
    config.api_version = C79CRT_DEVICE_API_VERSION;
    config.profile_id = "operator";
    config.title = "C79CRT API contract test";
    config.target_fps = 60U;
    config.audio_volume = 0U;
    config.boot_scene_id = C79CRT_BOOT_SCENE_C79;
    config.flags = C79CRT_DEVICE_FLAG_FORWARD_INPUT;
    passed &= require(
        c79crt_device_create(&config, &device) == C79CRT_STATUS_OK,
        "create opaque device"
    );
    memset(&capabilities, 0, sizeof(capabilities));
    capabilities.struct_size = sizeof(capabilities);
    passed &= require(
        c79crt_device_query_capabilities(device, &capabilities) ==
            C79CRT_STATUS_OK,
        "query capabilities"
    );
    passed &= require(
        capabilities.api_version == C79CRT_DEVICE_API_VERSION &&
        capabilities.columns == 80U && capabilities.rows == 25U &&
        (capabilities.feature_flags & C79CRT_CAP_INPUT_EVENTS) != 0U,
        "capability values"
    );
    passed &= require(
        c79crt_device_reset_snapshot(device) == C79CRT_STATUS_OK,
        "reset snapshot"
    );
    passed &= require(
        c79crt_device_submit_status(
            device, "DEVICE API", C79CRT_SEVERITY_OK
        ) == C79CRT_STATUS_OK,
        "submit status"
    );
    passed &= require(
        c79crt_device_submit_progress(device, "WORK", 3U, 10U) ==
            C79CRT_STATUS_OK,
        "submit progress"
    );
    passed &= require(
        c79crt_device_submit_alert(
            device, C79CRT_SEVERITY_WARNING, "SIMULATED WARNING"
        ) == C79CRT_STATUS_OK,
        "submit alert while audio is muted"
    );
    passed &= require(
        c79crt_device_request_prompt(device, "TEST> ") ==
            C79CRT_STATUS_OK,
        "request prompt"
    );
    passed &= require(
        c79crt_device_poll_input_event(device, &event, &has_event) ==
            C79CRT_STATUS_OK && !has_event,
        "empty input queue"
    );
    passed &= require(
        c79crt_device_submit_progress(device, "INVALID", 2U, 1U) ==
            C79CRT_STATUS_INVALID_ARGUMENT,
        "invalid progress rejected"
    );
    c79crt_device_request_close(device);
    c79crt_device_destroy(device);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: generic C device API lifecycle and semantics");
    return 0;
}
