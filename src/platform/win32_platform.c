#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>

#include "win32_platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define C79CRT_EVENT_CAPACITY 128U

struct C79CRTWin32Platform {
    HWND window;
    BITMAPINFO bitmap_info;
    LARGE_INTEGER frequency;
    LARGE_INTEGER start_counter;
    C79CRTPlatformEvent events[C79CRT_EVENT_CAPACITY];
    size_t event_head;
    size_t event_tail;
    size_t event_count;
    int running;
    int fullscreen;
    WINDOWPLACEMENT windowed_placement;
    LONG_PTR windowed_style;
    char audio_paths[C79CRT_AUDIO_CUE_COUNT][MAX_PATH];
    HWAVEOUT wave_out;
    WAVEHDR wave_header;
    uint8_t *wave_data;
};

static int build_audio_asset_path(
    char destination[MAX_PATH],
    const char *filename
)
{
    static const char relative_directory[] = "assets\\audio\\";
    DWORD executable_length;
    char *slash;
    size_t prefix_length;
    size_t filename_length;
    size_t total_length;
    if (destination == NULL || filename == NULL) {
        return 0;
    }
    executable_length = GetModuleFileNameA(NULL, destination, MAX_PATH);
    if (executable_length == 0U || executable_length >= MAX_PATH) {
        destination[0] = '\0';
        return 0;
    }
    slash = strrchr(destination, '\\');
    if (slash == NULL) {
        destination[0] = '\0';
        return 0;
    }
    prefix_length = (size_t)(slash + 1 - destination);
    filename_length = strlen(filename);
    total_length = prefix_length + sizeof(relative_directory) - 1U +
        filename_length;
    if (total_length >= MAX_PATH) {
        destination[0] = '\0';
        return 0;
    }
    memcpy(
        destination + prefix_length,
        relative_directory,
        sizeof(relative_directory) - 1U
    );
    memcpy(
        destination + prefix_length + sizeof(relative_directory) - 1U,
        filename,
        filename_length + 1U
    );
    return 1;
}

static uint16_t read_u16_le(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8U));
}

static uint32_t read_u32_le(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8U) |
        ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

static void release_audio(C79CRTWin32Platform *platform)
{
    if (platform == NULL) {
        return;
    }
    if (platform->wave_out != NULL) {
        (void)waveOutReset(platform->wave_out);
        if ((platform->wave_header.dwFlags & WHDR_PREPARED) != 0U) {
            (void)waveOutUnprepareHeader(
                platform->wave_out,
                &platform->wave_header,
                sizeof(platform->wave_header)
            );
        }
        (void)waveOutClose(platform->wave_out);
        platform->wave_out = NULL;
    }
    free(platform->wave_data);
    platform->wave_data = NULL;
    memset(&platform->wave_header, 0, sizeof(platform->wave_header));
}

static int load_and_play_pcm(
    C79CRTWin32Platform *platform,
    const char *path,
    uint32_t volume
)
{
    FILE *file;
    long file_size;
    uint8_t *file_data;
    size_t offset;
    const uint8_t *format_data = NULL;
    uint32_t format_size = 0U;
    const uint8_t *sample_data = NULL;
    uint32_t sample_size = 0U;
    WAVEFORMATEX format;
    size_t sample_index;

    if (platform == NULL || path == NULL || path[0] == '\0' ||
        volume == 0U || volume > 100U) {
        return 0;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    if (fseek(file, 0L, SEEK_END) != 0 ||
        (file_size = ftell(file)) < 44L || file_size > 16L * 1024L * 1024L ||
        fseek(file, 0L, SEEK_SET) != 0) {
        (void)fclose(file);
        return 0;
    }
    file_data = (uint8_t *)malloc((size_t)file_size);
    if (file_data == NULL || fread(
            file_data, 1U, (size_t)file_size, file
        ) != (size_t)file_size) {
        free(file_data);
        (void)fclose(file);
        return 0;
    }
    (void)fclose(file);
    if (memcmp(file_data, "RIFF", 4U) != 0 ||
        memcmp(file_data + 8U, "WAVE", 4U) != 0) {
        free(file_data);
        return 0;
    }
    offset = 12U;
    while (offset + 8U <= (size_t)file_size) {
        uint32_t chunk_size = read_u32_le(file_data + offset + 4U);
        size_t next = offset + 8U + chunk_size + (chunk_size & 1U);
        if (next > (size_t)file_size) {
            free(file_data);
            return 0;
        }
        if (memcmp(file_data + offset, "fmt ", 4U) == 0) {
            format_data = file_data + offset + 8U;
            format_size = chunk_size;
        } else if (memcmp(file_data + offset, "data", 4U) == 0) {
            sample_data = file_data + offset + 8U;
            sample_size = chunk_size;
        }
        offset = next;
    }
    if (format_data == NULL || format_size < 16U || sample_data == NULL ||
        read_u16_le(format_data) != WAVE_FORMAT_PCM ||
        (read_u16_le(format_data + 2U) != 1U &&
         read_u16_le(format_data + 2U) != 2U) ||
        read_u16_le(format_data + 14U) != 16U ||
        (sample_size & 1U) != 0U) {
        free(file_data);
        return 0;
    }
    memset(&format, 0, sizeof(format));
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = read_u16_le(format_data + 2U);
    format.nSamplesPerSec = read_u32_le(format_data + 4U);
    format.nAvgBytesPerSec = read_u32_le(format_data + 8U);
    format.nBlockAlign = read_u16_le(format_data + 12U);
    format.wBitsPerSample = 16U;
    release_audio(platform);
    platform->wave_data = (uint8_t *)malloc(sample_size);
    if (platform->wave_data == NULL) {
        free(file_data);
        return 0;
    }
    memcpy(platform->wave_data, sample_data, sample_size);
    free(file_data);
    for (sample_index = 0U; sample_index < sample_size;
         sample_index += 2U) {
        int16_t input = (int16_t)read_u16_le(
            platform->wave_data + sample_index
        );
        int32_t scaled = (int32_t)input * (int32_t)volume / 100;
        platform->wave_data[sample_index] = (uint8_t)(scaled & 0xFF);
        platform->wave_data[sample_index + 1U] =
            (uint8_t)((scaled >> 8) & 0xFF);
    }
    if (waveOutOpen(
            &platform->wave_out,
            WAVE_MAPPER,
            &format,
            0U,
            0U,
            CALLBACK_NULL
        ) != MMSYSERR_NOERROR) {
        release_audio(platform);
        return 0;
    }
    platform->wave_header.lpData = (LPSTR)platform->wave_data;
    platform->wave_header.dwBufferLength = sample_size;
    if (waveOutPrepareHeader(
            platform->wave_out,
            &platform->wave_header,
            sizeof(platform->wave_header)
        ) != MMSYSERR_NOERROR ||
        waveOutWrite(
            platform->wave_out,
            &platform->wave_header,
            sizeof(platform->wave_header)
        ) != MMSYSERR_NOERROR) {
        release_audio(platform);
        return 0;
    }
    return 1;
}

static const char window_class_name[] = "C79CRTWindowClass_v1";

static void push_event(
    C79CRTWin32Platform *platform,
    C79CRTPlatformEventType type,
    uint8_t character
)
{
    C79CRTPlatformEvent *event;
    if (platform == NULL ||
        platform->event_count >= C79CRT_EVENT_CAPACITY) {
        return;
    }
    event = &platform->events[platform->event_tail];
    event->type = type;
    event->character = character;
    platform->event_tail =
        (platform->event_tail + 1U) % C79CRT_EVENT_CAPACITY;
    ++platform->event_count;
}

static LRESULT CALLBACK window_proc(
    HWND window,
    UINT message,
    WPARAM wparam,
    LPARAM lparam
)
{
    C79CRTWin32Platform *platform =
        (C79CRTWin32Platform *)GetWindowLongPtrA(window, GWLP_USERDATA);

    if (message == WM_NCCREATE) {
        CREATESTRUCTA *create = (CREATESTRUCTA *)lparam;
        platform = (C79CRTWin32Platform *)create->lpCreateParams;
        SetWindowLongPtrA(window, GWLP_USERDATA, (LONG_PTR)platform);
        if (platform != NULL) {
            platform->window = window;
        }
    }

    switch (message) {
        case WM_CLOSE:
            if (platform != NULL) {
                platform->running = 0;
                push_event(platform, C79CRT_PLATFORM_EVENT_CLOSE, 0U);
            }
            DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            if (platform != NULL) {
                platform->running = 0;
                platform->window = NULL;
            }
            PostQuitMessage(0);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
        {
            PAINTSTRUCT paint;
            HDC dc = BeginPaint(window, &paint);
            RECT rect;
            HBRUSH brush = (HBRUSH)GetStockObject(BLACK_BRUSH);
            GetClientRect(window, &rect);
            FillRect(dc, &rect, brush);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_CHAR:
            if (platform != NULL) {
                uint8_t character = (uint8_t)(wparam & 0xFFU);
                if (character == 8U || character == 13U ||
                    character == 27U ||
                    (character >= 32U && character <= 126U)) {
                    push_event(
                        platform,
                        C79CRT_PLATFORM_EVENT_CHARACTER,
                        character
                    );
                }
            }
            return 0;
        case WM_KEYDOWN:
            if (platform != NULL && wparam == VK_F5) {
                push_event(platform, C79CRT_PLATFORM_EVENT_REBOOT, 0U);
                return 0;
            }
            if (platform != NULL && wparam == VK_F11) {
                push_event(platform, C79CRT_PLATFORM_EVENT_FULLSCREEN, 0U);
                return 0;
            }
            break;
        default:
            break;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

static C79CRTStatus register_window_class(HINSTANCE instance)
{
    WNDCLASSEXA window_class;
    ATOM atom;

    memset(&window_class, 0, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    window_class.lpszClassName = window_class_name;
    atom = RegisterClassExA(&window_class);
    if (atom == 0U && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_win32_create(
    const C79CRTProfile *profile,
    const char *title,
    C79CRTWin32Platform **out_platform
)
{
    C79CRTWin32Platform *platform;
    HINSTANCE instance;
    RECT window_rect;
    DWORD style = WS_OVERLAPPEDWINDOW;
    C79CRTStatus status;

    if (profile == NULL || title == NULL || out_platform == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_platform = NULL;
    status = c79crt_profile_validate(profile);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    platform = (C79CRTWin32Platform *)calloc(1U, sizeof(*platform));
    if (platform == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    if (!QueryPerformanceFrequency(&platform->frequency) ||
        !QueryPerformanceCounter(&platform->start_counter)) {
        free(platform);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }

    instance = GetModuleHandleA(NULL);
    status = register_window_class(instance);
    if (status != C79CRT_STATUS_OK) {
        free(platform);
        return status;
    }

    window_rect.left = 0;
    window_rect.top = 0;
    window_rect.right = (LONG)profile->default_window_width;
    window_rect.bottom = (LONG)profile->default_window_height;
    if (!AdjustWindowRectEx(&window_rect, style, FALSE, 0U)) {
        free(platform);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }

    platform->window = CreateWindowExA(
        0U,
        window_class_name,
        title,
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        window_rect.right - window_rect.left,
        window_rect.bottom - window_rect.top,
        NULL,
        NULL,
        instance,
        platform
    );
    if (platform->window == NULL) {
        free(platform);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }

    memset(&platform->bitmap_info, 0, sizeof(platform->bitmap_info));
    platform->bitmap_info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    platform->bitmap_info.bmiHeader.biWidth = (LONG)profile->logical_width;
    platform->bitmap_info.bmiHeader.biHeight =
        -(LONG)profile->logical_height;
    platform->bitmap_info.bmiHeader.biPlanes = 1U;
    platform->bitmap_info.bmiHeader.biBitCount = 32U;
    platform->bitmap_info.bmiHeader.biCompression = BI_RGB;
    platform->running = 1;
    {
        C79CRTAudioCue cue;
        static const char *const filenames[C79CRT_AUDIO_CUE_COUNT] = {
            "", "contact.wav", "checking.wav", "confirm_beep.wav",
            "warning.wav", "fault.wav", "crt_sync.wav"
        };
        for (cue = C79CRT_AUDIO_CONTACT;
             cue < C79CRT_AUDIO_CUE_COUNT;
             cue = (C79CRTAudioCue)(cue + 1)) {
            (void)build_audio_asset_path(
                platform->audio_paths[cue], filenames[cue]
            );
        }
    }
    platform->windowed_placement.length = sizeof(WINDOWPLACEMENT);

    ShowWindow(platform->window, SW_SHOW);
    UpdateWindow(platform->window);
    *out_platform = platform;
    return C79CRT_STATUS_OK;
}

void c79crt_win32_destroy(C79CRTWin32Platform *platform)
{
    if (platform != NULL) {
        release_audio(platform);
        if (platform->window != NULL && IsWindow(platform->window)) {
            DestroyWindow(platform->window);
        }
        free(platform);
    }
}

void c79crt_win32_pump(C79CRTWin32Platform *platform)
{
    MSG message;
    if (platform == NULL) {
        return;
    }
    while (PeekMessageA(&message, NULL, 0U, 0U, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            platform->running = 0;
            break;
        }
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
}

int c79crt_win32_poll_event(
    C79CRTWin32Platform *platform,
    C79CRTPlatformEvent *out_event
)
{
    if (platform == NULL || out_event == NULL ||
        platform->event_count == 0U) {
        return 0;
    }
    *out_event = platform->events[platform->event_head];
    platform->event_head =
        (platform->event_head + 1U) % C79CRT_EVENT_CAPACITY;
    --platform->event_count;
    return 1;
}

int c79crt_win32_running(const C79CRTWin32Platform *platform)
{
    return platform != NULL ? platform->running : 0;
}

int c79crt_win32_is_minimized(const C79CRTWin32Platform *platform)
{
    return platform != NULL && platform->window != NULL ?
        IsIconic(platform->window) != FALSE : 0;
}

void c79crt_win32_request_close(C79CRTWin32Platform *platform)
{
    if (platform != NULL && platform->window != NULL) {
        PostMessageA(platform->window, WM_CLOSE, 0U, 0);
    }
}

uint64_t c79crt_win32_now_ms(const C79CRTWin32Platform *platform)
{
    LARGE_INTEGER current;
    uint64_t ticks;
    if (platform == NULL || !QueryPerformanceCounter(&current)) {
        return 0U;
    }
    ticks = (uint64_t)(current.QuadPart - platform->start_counter.QuadPart);
    return ticks * 1000U / (uint64_t)platform->frequency.QuadPart;
}

C79CRTStatus c79crt_win32_present(
    C79CRTWin32Platform *platform,
    const C79CRTSurface *surface
)
{
    RECT client;
    HDC dc;
    int client_width;
    int client_height;
    int destination_width;
    int destination_height;
    int destination_x;
    int destination_y;
    double source_aspect;
    double client_aspect;

    if (platform == NULL || surface == NULL || surface->pixels == NULL ||
        platform->window == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    GetClientRect(platform->window, &client);
    client_width = client.right - client.left;
    client_height = client.bottom - client.top;
    if (client_width <= 0 || client_height <= 0) {
        return C79CRT_STATUS_OK;
    }
    source_aspect = (double)surface->width / (double)surface->height;
    client_aspect = (double)client_width / (double)client_height;
    if (client_aspect > source_aspect) {
        destination_height = client_height;
        destination_width = (int)((double)client_height * source_aspect);
    } else {
        destination_width = client_width;
        destination_height = (int)((double)client_width / source_aspect);
    }
    destination_x = (client_width - destination_width) / 2;
    destination_y = (client_height - destination_height) / 2;

    dc = GetDC(platform->window);
    if (dc == NULL) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    PatBlt(dc, 0, 0, client_width, client_height, BLACKNESS);
    SetStretchBltMode(dc, COLORONCOLOR);
    if (StretchDIBits(
            dc,
            destination_x,
            destination_y,
            destination_width,
            destination_height,
            0,
            0,
            (int)surface->width,
            (int)surface->height,
            surface->pixels,
            &platform->bitmap_info,
            DIB_RGB_COLORS,
            SRCCOPY
        ) == (int)GDI_ERROR) {
        ReleaseDC(platform->window, dc);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    ReleaseDC(platform->window, dc);
    return C79CRT_STATUS_OK;
}

void c79crt_win32_toggle_fullscreen(C79CRTWin32Platform *platform)
{
    MONITORINFO monitor_info;
    if (platform == NULL || platform->window == NULL) {
        return;
    }
    if (!platform->fullscreen) {
        platform->windowed_style = GetWindowLongPtrA(
            platform->window, GWL_STYLE
        );
        platform->windowed_placement.length = sizeof(WINDOWPLACEMENT);
        GetWindowPlacement(platform->window, &platform->windowed_placement);
        monitor_info.cbSize = sizeof(monitor_info);
        if (GetMonitorInfoA(
                MonitorFromWindow(
                    platform->window, MONITOR_DEFAULTTONEAREST
                ),
                &monitor_info
            )) {
            SetWindowLongPtrA(
                platform->window,
                GWL_STYLE,
                platform->windowed_style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW
            );
            SetWindowPos(
                platform->window,
                HWND_TOP,
                monitor_info.rcMonitor.left,
                monitor_info.rcMonitor.top,
                monitor_info.rcMonitor.right - monitor_info.rcMonitor.left,
                monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED
            );
            platform->fullscreen = 1;
        }
    } else {
        SetWindowLongPtrA(
            platform->window, GWL_STYLE, platform->windowed_style
        );
        SetWindowPlacement(platform->window, &platform->windowed_placement);
        SetWindowPos(
            platform->window,
            NULL,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED
        );
        platform->fullscreen = 0;
    }
}

void c79crt_win32_bell(C79CRTWin32Platform *platform)
{
    c79crt_win32_play_audio(platform, C79CRT_AUDIO_CONFIRM, 100U);
}

void c79crt_win32_play_audio(
    C79CRTWin32Platform *platform,
    C79CRTAudioCue cue,
    uint32_t volume
)
{
    if (platform == NULL || cue <= C79CRT_AUDIO_NONE ||
        cue >= C79CRT_AUDIO_CUE_COUNT || volume == 0U || volume > 100U) {
        return;
    }
    (void)load_and_play_pcm(
        platform, platform->audio_paths[cue], volume
    );
}
