#ifndef C79CRT_DISPLAY_H
#define C79CRT_DISPLAY_H

#include "c79crt/profile.h"
#include "c79crt/runtime.h"
#include "c79crt/screen.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

typedef enum {
    C79CRT_SEVERITY_OK = 0,
    C79CRT_SEVERITY_WARNING,
    C79CRT_SEVERITY_ERROR,
    C79CRT_SEVERITY_CRITICAL
} C79CRTSeverity;

typedef struct C79CRTDisplay C79CRTDisplay;

C79CRTStatus c79crt_display_create(
    const C79CRTProfile *profile,
    C79CRTDisplay **out_display
);
void c79crt_display_destroy(C79CRTDisplay *display);
C79CRTStatus c79crt_display_reset(C79CRTDisplay *display, uint64_t now_ms);

C79CRTStatus c79crt_display_clear(C79CRTDisplay *display);
C79CRTStatus c79crt_display_set_cursor(
    C79CRTDisplay *display,
    size_t x,
    size_t y
);
C79CRTStatus c79crt_display_set_style(
    C79CRTDisplay *display,
    C79CRTColor foreground,
    C79CRTColor background,
    uint8_t attributes
);
C79CRTStatus c79crt_display_write(
    C79CRTDisplay *display,
    const char *text
);
C79CRTStatus c79crt_display_type(
    C79CRTDisplay *display,
    const char *text,
    uint16_t interval_ms
);
C79CRTStatus c79crt_display_newline(C79CRTDisplay *display);
C79CRTStatus c79crt_display_wait(
    C79CRTDisplay *display,
    uint32_t duration_ms
);
C79CRTStatus c79crt_display_status_at(
    C79CRTDisplay *display,
    size_t row,
    const char *label,
    C79CRTSeverity severity
);
C79CRTStatus c79crt_display_status(
    C79CRTDisplay *display,
    C79CRTSeverity severity
);
C79CRTStatus c79crt_display_bell(C79CRTDisplay *display);
C79CRTStatus c79crt_display_audio_cue(
    C79CRTDisplay *display,
    C79CRTAudioCue cue
);
C79CRTStatus c79crt_display_enter_input(C79CRTDisplay *display);
C79CRTStatus c79crt_display_leave_input(C79CRTDisplay *display);

C79CRTStatus c79crt_display_update(
    C79CRTDisplay *display,
    uint32_t delta_ms,
    uint64_t now_ms
);
int c79crt_display_is_idle(const C79CRTDisplay *display);
int c79crt_display_input_mode(const C79CRTDisplay *display);
size_t c79crt_display_queue_depth(const C79CRTDisplay *display);
int c79crt_display_take_bell(C79CRTDisplay *display);
C79CRTAudioCue c79crt_display_take_audio_cue(C79CRTDisplay *display);
int c79crt_display_take_critical_event(C79CRTDisplay *display);
const C79CRTScreen *c79crt_display_screen(const C79CRTDisplay *display);
C79CRTScreen *c79crt_display_screen_internal(C79CRTDisplay *display);
const C79CRTProfile *c79crt_display_profile(const C79CRTDisplay *display);

#endif
