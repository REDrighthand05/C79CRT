#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/app.h"
#include "c79crt/status.h"

#include <string.h>

int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE previous_instance,
    LPSTR command_line,
    int show_command
)
{
    C79CRTAppConfig config;
    C79CRTApp *app = NULL;
    C79CRTStatus status;
    char message[160];

    (void)instance;
    (void)previous_instance;
    (void)show_command;

    config.title = "C79 CRT Terminal Frontend";
    config.profile_id =
        command_line != NULL && strstr(command_line, "--clean") != NULL ?
            "clean" : "exidy";
    config.boot_scene_id =
        command_line != NULL && strstr(command_line, "--reference") != NULL ?
            C79CRT_BOOT_SCENE_REFERENCE : C79CRT_BOOT_SCENE_C79;
    config.host_connected =
        command_line != NULL && strstr(command_line, "--host") != NULL;
    config.enable_audio =
        command_line != NULL && strstr(command_line, "--audio") != NULL;
    config.enable_pipe =
        command_line == NULL || strstr(command_line, "--no-pipe") == NULL;
    config.pipe_name = NULL;

    status = c79crt_app_create(&config, &app);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_app_run(app);
    }
    if (status != C79CRT_STATUS_OK) {
        (void)wsprintfA(
            message,
            "C79 CRT terminated with error: %s",
            c79crt_status_string(status)
        );
        (void)MessageBoxA(
            NULL, message, "C79 CRT Error", MB_OK | MB_ICONERROR
        );
    }
    c79crt_app_destroy(app);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
