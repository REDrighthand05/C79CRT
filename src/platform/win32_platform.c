#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>

#include "win32_platform.h"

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
    char confirm_sound[MAX_PATH];
};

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
    if (GetModuleFileNameA(NULL, platform->confirm_sound, MAX_PATH) != 0U) {
        char *slash = strrchr(platform->confirm_sound, '\\');
        if (slash != NULL) {
            (void)strcpy(slash + 1, "assets\\audio\\confirm_beep.wav");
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
    if (platform != NULL && platform->confirm_sound[0] != '\0' &&
        PlaySoundA(
            platform->confirm_sound, NULL,
            SND_FILENAME | SND_ASYNC | SND_NODEFAULT
        )) {
        return;
    }
    (void)MessageBeep(MB_ICONWARNING);
}
