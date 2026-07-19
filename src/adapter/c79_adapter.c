#include "c79crt/adapter.h"

#include <stdio.h>

static C79CRTStatus set_and_type(
    C79CRTDisplay *display,
    size_t x,
    size_t y,
    C79CRTColor color,
    uint8_t attributes,
    const char *text,
    uint16_t interval_ms
)
{
    C79CRTStatus status;
    status = c79crt_display_set_cursor(display, x, y);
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

static C79CRTStatus enqueue_prompt(
    C79CRTDisplay *display,
    size_t x,
    size_t y
)
{
    C79CRTStatus status;
    status = c79crt_display_set_cursor(display, x, y);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            display,
            C79CRT_COLOR_INPUT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, "> ");
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(display);
    }
    return status;
}

C79CRTStatus c79crt_adapter_enqueue_boot(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
)
{
    const C79CRTProfile *profile;
    C79CRTStatus status;
    int boards_ok;

    if (display == NULL || report == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    profile = c79crt_display_profile(display);
    boards_ok = report->runtime_ok && report->renderer_ok &&
        report->compositor_ok;

    status = c79crt_display_clear(display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, 100U);
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->boot_origin_x, 2U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "system startup",
            (uint16_t)profile->header_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->line_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->boot_origin_x, 4U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "C79 BIOS", (uint16_t)profile->header_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->boot_origin_x, 5U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "VERSION 0.9", (uint16_t)profile->header_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->boot_origin_x, 6U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "COPYRIGHT (C) 2026 REDRIGHTHAND05.",
            (uint16_t)profile->header_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->section_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->boot_origin_x, 9U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "System self-check",
            (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status_at(
            display, 11U, "BEGIN MEMORY BOARD, Memory Address",
            report->memory_ok ?
                C79CRT_SEVERITY_OK : C79CRT_SEVERITY_CRITICAL
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->body_column + 4U, 13U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "THE TOP OF RAM IS 7FFF HEX.",
            (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->body_column + 4U, 14U,
            C79CRT_COLOR_DEFAULT_TEXT, C79CRT_CELL_BRIGHT,
            "STACK BEGINS FROM 7F90 HEX.",
            (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_wait(display, profile->section_pause_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status_at(
            display, 17U, "BEGIN CPU/SYSTEM BOARDS",
            boards_ok ? C79CRT_SEVERITY_OK : C79CRT_SEVERITY_CRITICAL
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->body_column + 4U, 19U,
            C79CRT_COLOR_DEFAULT_TEXT, 0U,
            "Started Initialize DisplayRuntime",
            (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status_at(
            display, 20U,
            report->host_connected ?
                "External Host Link: CONNECTED" :
                "External Host Link: DETACHED",
            report->host_connected ?
                C79CRT_SEVERITY_OK : C79CRT_SEVERITY_WARNING
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status_at(
            display, 21U, "Mounted /display",
            report->shell_ok ?
                C79CRT_SEVERITY_OK : C79CRT_SEVERITY_ERROR
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = set_and_type(
            display, profile->body_column + 4U, 22U,
            report->host_connected ?
                C79CRT_COLOR_SUCCESS : C79CRT_COLOR_WARNING,
            0U,
            report->host_connected ?
                "Host online. Ready to receive." :
                "Standalone monitor ready.",
            (uint16_t)profile->typing_interval_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = enqueue_prompt(
            display, profile->body_column + 4U, 24U
        );
    }
    return status;
}

C79CRTStatus c79crt_adapter_emit_event(
    C79CRTDisplay *display,
    const C79CRTEvent *event
)
{
    char line[220];
    int written;
    C79CRTColor color = C79CRT_COLOR_DEFAULT_TEXT;
    C79CRTStatus status;

    if (display == NULL || event == NULL || event->name == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    switch (event->type) {
        case C79CRT_EVENT_CORE_INITIALIZED:
        case C79CRT_EVENT_MODULE_LOADED:
            color = C79CRT_COLOR_SUCCESS;
            break;
        case C79CRT_EVENT_MODULE_FAILED:
        case C79CRT_EVENT_TASK_FAILED:
            color = C79CRT_COLOR_ERROR;
            break;
        case C79CRT_EVENT_TASK_PROGRESS:
        case C79CRT_EVENT_RESOURCE_STATUS:
            color = C79CRT_COLOR_DIM_TEXT;
            break;
        case C79CRT_EVENT_TASK_CREATED:
            break;
        default:
            return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (event->value != 0U) {
        written = snprintf(
            line, sizeof(line), "%s: %s %u%%",
            event->name,
            event->detail != NULL ? event->detail : "",
            event->value
        );
    } else {
        written = snprintf(
            line, sizeof(line), "%s: %s",
            event->name,
            event->detail != NULL ? event->detail : ""
        );
    }
    if (written < 0 || (size_t)written >= sizeof(line)) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    status = c79crt_display_set_style(
        display, color, C79CRT_COLOR_BACKGROUND, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, line);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(display);
    }
    return status;
}
