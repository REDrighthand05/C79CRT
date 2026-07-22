#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include "c79crt/app.h"
#include "c79crt/status.h"

#include <stdlib.h>
#include <string.h>

typedef BOOL (WINAPI *SetDpiAwarenessFn)(HANDLE value);
typedef BOOL (WINAPI *SetLegacyDpiAwareFn)(void);

static const char usage_text[] =
    "C79CRT Authentic\n\n"
    "--profile NAME       exidy, clean, operator, demonstration\n"
    "--scene NAME         c79 or reference\n"
    "--reference          alias for --scene reference\n"
    "--audio              enable semantic audio cues\n"
    "--volume 0..100      per-terminal audio volume\n"
    "--fps 60|75          standalone render cadence\n"
    "--host               report an attached host during C79 self-check\n"
    "--no-pipe            disable Pipe v2 and v3\n"
    "--no-pipe-v2         disable legacy display-only Pipe v2\n"
    "--no-pipe-v3         disable duplex Terminal Protocol v3\n"
    "--help               show this help\n\n"
    "Reference commands: start, port 21, port open 21, ping, y";

static int copy_utf8(char *target, size_t capacity, const wchar_t *source)
{
    int required;
    if (target == NULL || capacity == 0U || source == NULL) {
        return 0;
    }
    required = WideCharToMultiByte(
        CP_UTF8, 0U, source, -1, target, (int)capacity, NULL, NULL
    );
    return required > 0 && (size_t)required <= capacity;
}

static int parse_uint(const wchar_t *text, uint32_t *out_value)
{
    wchar_t *end = NULL;
    unsigned long value;
    if (text == NULL || out_value == NULL || *text == L'\0') {
        return 0;
    }
    value = wcstoul(text, &end, 10);
    if (end == text || *end != L'\0' || value > UINT32_MAX) {
        return 0;
    }
    *out_value = (uint32_t)value;
    return 1;
}

static void enable_high_dpi(void)
{
    HMODULE user32_module = GetModuleHandleA("user32.dll");
    if (user32_module != NULL) {
        FARPROC entry = GetProcAddress(
            user32_module, "SetProcessDpiAwarenessContext"
        );
        if (entry != NULL && sizeof(entry) == sizeof(SetDpiAwarenessFn)) {
            SetDpiAwarenessFn function;
            memcpy(&function, &entry, sizeof(function));
            (void)function((HANDLE)(LONG_PTR)-4);
        } else {
            entry = GetProcAddress(user32_module, "SetProcessDPIAware");
            if (entry != NULL &&
                sizeof(entry) == sizeof(SetLegacyDpiAwareFn)) {
                SetLegacyDpiAwareFn legacy_function;
                memcpy(
                    &legacy_function, &entry, sizeof(legacy_function)
                );
                (void)legacy_function();
            }
        }
    }
}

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
    char message[256];
    char profile_id[32] = "demonstration";
    int pipe_v2_enabled = 1;
    int pipe_v3_enabled = 1;
    int argument_count = 0;
    wchar_t **arguments;
    int index;
    int valid = 1;

    (void)instance;
    (void)previous_instance;
    (void)command_line;
    (void)show_command;
    enable_high_dpi();
    memset(&config, 0, sizeof(config));
    config.title = "C79 CRT Terminal Frontend";
    config.profile_id = profile_id;
    config.boot_scene_id = C79CRT_BOOT_SCENE_C79;
    config.target_fps = 60U;
    config.audio_volume = 70U;
    arguments = CommandLineToArgvW(GetCommandLineW(), &argument_count);
    if (arguments == NULL) {
        return 1;
    }
    for (index = 1; index < argument_count && valid; ++index) {
        if (wcscmp(arguments[index], L"--help") == 0) {
            (void)MessageBoxA(NULL, usage_text, "C79CRT Help", MB_OK);
            LocalFree(arguments);
            return 0;
        } else if (wcscmp(arguments[index], L"--audio") == 0) {
            config.enable_audio = 1;
        } else if (wcscmp(arguments[index], L"--host") == 0) {
            config.host_connected = 1;
        } else if (wcscmp(arguments[index], L"--reference") == 0) {
            config.boot_scene_id = C79CRT_BOOT_SCENE_REFERENCE;
        } else if (wcscmp(arguments[index], L"--clean") == 0) {
            memcpy(profile_id, "clean", sizeof("clean"));
        } else if (wcscmp(arguments[index], L"--no-pipe") == 0) {
            pipe_v2_enabled = 0;
            pipe_v3_enabled = 0;
        } else if (wcscmp(arguments[index], L"--no-pipe-v2") == 0) {
            pipe_v2_enabled = 0;
        } else if (wcscmp(arguments[index], L"--no-pipe-v3") == 0) {
            pipe_v3_enabled = 0;
        } else if (wcscmp(arguments[index], L"--profile") == 0 &&
                   index + 1 < argument_count) {
            valid = copy_utf8(
                profile_id, sizeof(profile_id), arguments[++index]
            ) && c79crt_profile_find(profile_id) != NULL;
        } else if (wcscmp(arguments[index], L"--scene") == 0 &&
                   index + 1 < argument_count) {
            ++index;
            if (wcscmp(arguments[index], L"c79") == 0) {
                config.boot_scene_id = C79CRT_BOOT_SCENE_C79;
            } else if (wcscmp(arguments[index], L"reference") == 0) {
                config.boot_scene_id = C79CRT_BOOT_SCENE_REFERENCE;
            } else {
                valid = 0;
            }
        } else if (wcscmp(arguments[index], L"--fps") == 0 &&
                   index + 1 < argument_count) {
            valid = parse_uint(arguments[++index], &config.target_fps) &&
                (config.target_fps == 60U || config.target_fps == 75U);
        } else if (wcscmp(arguments[index], L"--volume") == 0 &&
                   index + 1 < argument_count) {
            valid = parse_uint(arguments[++index], &config.audio_volume) &&
                config.audio_volume <= 100U;
        } else {
            valid = 0;
        }
    }
    LocalFree(arguments);
    if (!valid) {
        (void)MessageBoxA(
            NULL, usage_text, "Invalid C79CRT option",
            MB_OK | MB_ICONERROR
        );
        return 2;
    }
    config.enable_pipe = pipe_v2_enabled;
    config.pipe_name = NULL;
    config.enable_pipe_v3 = pipe_v3_enabled;
    config.pipe_v3_name = NULL;
    config.forward_input = 0;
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
