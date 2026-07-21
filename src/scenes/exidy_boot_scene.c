#include "boot_scene_internal.h"

#include "c79crt/profile.h"
#include "c79crt/screen.h"

#include <stddef.h>

typedef struct {
    const char *label;
    const char *detail_one;
    const char *detail_two;
    size_t row;
    C79CRTSeverity severity;
    uint32_t pre_check_pause_ms;
    uint32_t result_pause_ms;
    uint32_t after_pause_ms;
} C79CRTDiagnosticStep;

static C79CRTStatus type_at(
    C79CRTDisplay *display,
    size_t x,
    size_t y,
    C79CRTColor color,
    uint8_t attributes,
    const char *text,
    uint16_t interval_ms
)
{
    C79CRTStatus status = c79crt_display_set_cursor(display, x, y);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            display, color, C79CRT_COLOR_BACKGROUND, attributes
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_type(display, text, interval_ms);
    }
    return status;
}

static C79CRTStatus enqueue_diagnostic(
    C79CRTDisplay *display,
    const C79CRTProfile *profile,
    const C79CRTDiagnosticStep *step
)
{
    C79CRTStatus status;
    status = type_at(
        display, profile->boot_origin_x, step->row,
        C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
        step->label, (uint16_t)profile->typing_interval_ms
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_audio_cue(
            display, C79CRT_AUDIO_CHECKING
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, step->pre_check_pause_ms);
    }
    if (status == C79CRT_STATUS_OK && step->detail_one != NULL) {
        status = type_at(
            display, profile->body_column, step->row + 2U,
            C79CRT_COLOR_DEFAULT_TEXT, 0U,
            step->detail_one, (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK && step->detail_two != NULL) {
        status = type_at(
            display, profile->body_column, step->row + 3U,
            C79CRT_COLOR_DEFAULT_TEXT, 0U,
            step->detail_two, (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, step->result_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_cursor(
            display, profile->status_column, step->row
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status(display, step->severity);
    }
    if (status == C79CRT_STATUS_OK) {
        C79CRTAudioCue cue = C79CRT_AUDIO_CONFIRM;
        if (step->severity == C79CRT_SEVERITY_WARNING) {
            cue = C79CRT_AUDIO_WARNING;
        } else if (step->severity == C79CRT_SEVERITY_ERROR ||
                   step->severity == C79CRT_SEVERITY_CRITICAL) {
            cue = C79CRT_AUDIO_FAULT;
        }
        status = c79crt_display_audio_cue(display, cue);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, step->after_pause_ms);
    }
    return status;
}

static C79CRTStatus enqueue_header(C79CRTDisplay *display)
{
    const C79CRTProfile *profile = c79crt_display_profile(display);
    C79CRTStatus status = c79crt_display_clear(display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_audio_cue(display, C79CRT_AUDIO_CRT_SYNC);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, 100U);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 2U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "system startup", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->line_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 4U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "C79 BIOS", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 5U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "VERSION 1.1", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 6U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "AUTHENTIC TERMINAL PROFILE", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->section_pause_ms);
    }
    return status;
}

C79CRTStatus c79crt_exidy_boot_scene_enqueue_c79(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
)
{
    const C79CRTProfile *profile;
    C79CRTDiagnosticStep memory;
    C79CRTDiagnosticStep runtime;
    C79CRTDiagnosticStep host;
    C79CRTStatus status;

    if (display == NULL || report == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    profile = c79crt_display_profile(display);
    memory = (C79CRTDiagnosticStep){
        "BEGIN MEMORY BOARD, SCREEN MODEL",
        "80 x 25 CELLS ALLOCATED.",
        "SCREEN STORAGE BOUNDS VERIFIED.",
        10U,
        report->memory_ok ? C79CRT_SEVERITY_OK : C79CRT_SEVERITY_CRITICAL,
        280U, 140U, profile->section_pause_ms
    };
    runtime = (C79CRTDiagnosticStep){
        "BEGIN CPU/SYSTEM BOARDS, RUNTIME",
        "DISPLAY RUNTIME INITIALIZED.",
        "RENDERER AND COMPOSITOR LINKED.",
        16U,
        (report->runtime_ok && report->renderer_ok && report->compositor_ok) ?
            C79CRT_SEVERITY_OK : C79CRT_SEVERITY_CRITICAL,
        340U, 160U, profile->section_pause_ms
    };
    host = (C79CRTDiagnosticStep){
        report->host_connected ? "EXTERNAL HOST LINK" : "EXTERNAL HOST LINK: DETACHED",
        report->host_connected ? "HOST TRANSPORT AVAILABLE." : "STANDALONE MONITOR MODE.",
        report->shell_ok ? "COMMAND SHELL READY." : "COMMAND SHELL UNAVAILABLE.",
        20U,
        report->host_connected ? C79CRT_SEVERITY_OK : C79CRT_SEVERITY_WARNING,
        180U, 120U, 0U
    };

    status = enqueue_header(display);
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 8U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "System self-check", (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_diagnostic(display, profile, &memory);
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_diagnostic(display, profile, &runtime);
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_diagnostic(display, profile, &host);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->body_column, 24U,
            C79CRT_COLOR_SUCCESS, 0U, "Ready to receive.",
            (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(display);
    }
    return status;
}

C79CRTStatus c79crt_exidy_boot_scene_enqueue_reference(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
)
{
    const C79CRTProfile *profile;
    C79CRTDiagnosticStep memory;
    C79CRTDiagnosticStep system;
    C79CRTStatus status;
    (void)report;

    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    profile = c79crt_display_profile(display);
    memory = (C79CRTDiagnosticStep){
        "BEGIN MEMORY BOARD, Memory Address",
        "THE TOP OF RAM IS 7FFF HEX.",
        "STACK BEGINS FROM 7F90 HEX.",
        10U, C79CRT_SEVERITY_OK, 420U, 180U, profile->section_pause_ms
    };
    system = (C79CRTDiagnosticStep){
        "BEGIN CPU/SYSTEM BOARDS, Line Exchange",
        "Started Initialize ExtIOStream",
        "External Storage Device Detected @ 9F HEX.",
        16U, C79CRT_SEVERITY_OK, 450U, 180U, 0U
    };
    status = c79crt_display_clear(display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_audio_cue(display, C79CRT_AUDIO_CRT_SYNC);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 2U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "system startup", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->line_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 4U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "EXITY BIOS", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 5U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "VERSION 1.0", (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 6U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "COPYRIGHT (C) 1978 BY EXITY TECHNOLOGY.",
            (uint16_t)profile->header_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->section_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->boot_origin_x, 8U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "System self-check", (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_diagnostic(display, profile, &memory);
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_diagnostic(display, profile, &system);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->body_column, 21U,
            C79CRT_COLOR_DEFAULT_TEXT, 0U, "Mounting /boot...",
            (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, 260U);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->body_column, 22U,
            C79CRT_COLOR_SUCCESS, 0U, "Mounted /boot [ OK ]",
            (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->body_column, 23U,
            C79CRT_COLOR_DEFAULT_TEXT, 0U, "Running 'init.s'...",
            (uint16_t)profile->typing_interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = type_at(display, profile->body_column, 24U,
            C79CRT_COLOR_INPUT, 0U, ">", 0U);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(display);
    }
    return status;
}
