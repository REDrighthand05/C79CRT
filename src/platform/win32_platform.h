#ifndef C79CRT_WIN32_PLATFORM_H
#define C79CRT_WIN32_PLATFORM_H

#include "c79crt/profile.h"
#include "c79crt/audio.h"
#include "c79crt/render.h"
#include "c79crt/status.h"

#include <stdint.h>

typedef enum {
    C79CRT_PLATFORM_EVENT_CHARACTER = 1,
    C79CRT_PLATFORM_EVENT_REBOOT,
    C79CRT_PLATFORM_EVENT_FULLSCREEN,
    C79CRT_PLATFORM_EVENT_CLOSE
} C79CRTPlatformEventType;

typedef struct {
    C79CRTPlatformEventType type;
    uint8_t character;
} C79CRTPlatformEvent;

typedef struct C79CRTWin32Platform C79CRTWin32Platform;

C79CRTStatus c79crt_win32_create(
    const C79CRTProfile *profile,
    const char *title,
    C79CRTWin32Platform **out_platform
);
void c79crt_win32_destroy(C79CRTWin32Platform *platform);
void c79crt_win32_pump(C79CRTWin32Platform *platform);
int c79crt_win32_poll_event(
    C79CRTWin32Platform *platform,
    C79CRTPlatformEvent *out_event
);
int c79crt_win32_running(const C79CRTWin32Platform *platform);
int c79crt_win32_is_minimized(const C79CRTWin32Platform *platform);
void c79crt_win32_request_close(C79CRTWin32Platform *platform);
uint64_t c79crt_win32_now_ms(const C79CRTWin32Platform *platform);
C79CRTStatus c79crt_win32_present(
    C79CRTWin32Platform *platform,
    const C79CRTSurface *surface
);
void c79crt_win32_toggle_fullscreen(C79CRTWin32Platform *platform);
void c79crt_win32_bell(C79CRTWin32Platform *platform);
void c79crt_win32_play_audio(
    C79CRTWin32Platform *platform,
    C79CRTAudioCue cue,
    uint32_t volume
);

#endif
