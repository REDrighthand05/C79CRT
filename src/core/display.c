#include "c79crt/display.h"

#include "c79crt/opcode.h"

#include <stdlib.h>
#include <string.h>

struct C79CRTDisplay {
    const C79CRTProfile *profile;
    C79CRTScreen *screen;
    C79CRTOpcodeQueue *queue;
    C79CRTRuntime *runtime;
};

static void opcode_init(C79CRTOpcode *operation, C79CRTOpcodeType type)
{
    memset(operation, 0, sizeof(*operation));
    operation->version = C79CRT_OPCODE_VERSION;
    operation->type = (uint16_t)type;
}

static C79CRTStatus enqueue_simple(
    C79CRTDisplay *display,
    C79CRTOpcodeType type
)
{
    C79CRTOpcode operation;
    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, type);
    return c79crt_opcode_queue_push(display->queue, &operation);
}

static C79CRTStatus enqueue_text_chunks(
    C79CRTDisplay *display,
    const char *text,
    uint16_t interval_ms
)
{
    size_t length;
    size_t offset;
    size_t required;
    C79CRTOpcode operation;
    C79CRTStatus status;

    if (display == NULL || text == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    length = strlen(text);
    if (length == 0U) {
        return C79CRT_STATUS_OK;
    }
    required = (length + C79CRT_OPCODE_TEXT_MAX - 1U) /
        C79CRT_OPCODE_TEXT_MAX;
    if (required >
        c79crt_opcode_queue_capacity(display->queue) -
        c79crt_opcode_queue_count(display->queue)) {
        return C79CRT_STATUS_QUEUE_FULL;
    }

    for (offset = 0U; offset < length;) {
        size_t chunk = length - offset;
        if (chunk > C79CRT_OPCODE_TEXT_MAX) {
            chunk = C79CRT_OPCODE_TEXT_MAX;
        }
        opcode_init(&operation, C79CRT_OP_WRITE_TEXT);
        operation.interval_ms = interval_ms;
        operation.text_length = (uint16_t)chunk;
        operation.payload_length = (uint32_t)chunk;
        memcpy(operation.text, text + offset, chunk);
        operation.text[chunk] = '\0';
        status = c79crt_opcode_queue_push(display->queue, &operation);
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
        offset += chunk;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_display_create(
    const C79CRTProfile *profile,
    C79CRTDisplay **out_display
)
{
    C79CRTDisplay *display;
    C79CRTStatus status;

    if (out_display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_display = NULL;
    status = c79crt_profile_validate(profile);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }

    display = (C79CRTDisplay *)calloc(1U, sizeof(*display));
    if (display == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    display->profile = profile;
    status = c79crt_screen_create(
        profile->columns,
        profile->rows,
        &display->screen
    );
    if (status != C79CRT_STATUS_OK) {
        free(display);
        return status;
    }
    status = c79crt_opcode_queue_create(&display->queue);
    if (status != C79CRT_STATUS_OK) {
        c79crt_screen_destroy(display->screen);
        free(display);
        return status;
    }
    status = c79crt_runtime_create(
        display->screen,
        display->queue,
        &display->runtime
    );
    if (status != C79CRT_STATUS_OK) {
        c79crt_opcode_queue_destroy(display->queue);
        c79crt_screen_destroy(display->screen);
        free(display);
        return status;
    }
    *out_display = display;
    return C79CRT_STATUS_OK;
}

void c79crt_display_destroy(C79CRTDisplay *display)
{
    if (display != NULL) {
        c79crt_runtime_destroy(display->runtime);
        c79crt_opcode_queue_destroy(display->queue);
        c79crt_screen_destroy(display->screen);
        free(display);
    }
}

C79CRTStatus c79crt_display_reset(C79CRTDisplay *display, uint64_t now_ms)
{
    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    c79crt_opcode_queue_clear(display->queue);
    c79crt_runtime_reset(display->runtime);
    return c79crt_screen_clear(
        display->screen,
        C79CRT_COLOR_DEFAULT_TEXT,
        C79CRT_COLOR_BACKGROUND,
        now_ms
    );
}

C79CRTStatus c79crt_display_clear(C79CRTDisplay *display)
{
    C79CRTOpcode operation;
    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, C79CRT_OP_CLEAR_SCREEN);
    operation.foreground = (uint8_t)C79CRT_COLOR_DEFAULT_TEXT;
    operation.background = (uint8_t)C79CRT_COLOR_BACKGROUND;
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_set_cursor(
    C79CRTDisplay *display,
    size_t x,
    size_t y
)
{
    C79CRTOpcode operation;
    if (display == NULL || x > UINT16_MAX || y > UINT16_MAX ||
        x >= display->profile->columns || y >= display->profile->rows) {
        return C79CRT_STATUS_OUT_OF_BOUNDS;
    }
    opcode_init(&operation, C79CRT_OP_SET_CURSOR);
    operation.x = (uint16_t)x;
    operation.y = (uint16_t)y;
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_set_style(
    C79CRTDisplay *display,
    C79CRTColor foreground,
    C79CRTColor background,
    uint8_t attributes
)
{
    C79CRTOpcode operation;
    if (display == NULL || foreground >= C79CRT_PALETTE_SIZE ||
        background >= C79CRT_PALETTE_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, C79CRT_OP_SET_STYLE);
    operation.foreground = (uint8_t)foreground;
    operation.background = (uint8_t)background;
    operation.attributes = attributes;
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_write(
    C79CRTDisplay *display,
    const char *text
)
{
    return enqueue_text_chunks(display, text, 0U);
}

C79CRTStatus c79crt_display_type(
    C79CRTDisplay *display,
    const char *text,
    uint16_t interval_ms
)
{
    return enqueue_text_chunks(display, text, interval_ms);
}

C79CRTStatus c79crt_display_newline(C79CRTDisplay *display)
{
    return enqueue_simple(display, C79CRT_OP_NEWLINE);
}

C79CRTStatus c79crt_display_wait(
    C79CRTDisplay *display,
    uint32_t duration_ms
)
{
    C79CRTOpcode operation;
    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, C79CRT_OP_WAIT);
    operation.duration_ms = duration_ms;
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_status_at(
    C79CRTDisplay *display,
    size_t row,
    const char *label,
    C79CRTSeverity severity
)
{
    C79CRTStatus status;

    if (display == NULL || label == NULL || row >= display->profile->rows) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (c79crt_opcode_queue_capacity(display->queue) -
        c79crt_opcode_queue_count(display->queue) < 4U) {
        return C79CRT_STATUS_QUEUE_FULL;
    }

    status = c79crt_display_set_cursor(
        display, display->profile->body_column, row
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, label);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_cursor(
            display, display->profile->status_column, row
        );
    }
    if (status != C79CRT_STATUS_OK) {
        return status;
    }

    return c79crt_display_status(display, severity);
}

C79CRTStatus c79crt_display_status(
    C79CRTDisplay *display,
    C79CRTSeverity severity
)
{
    C79CRTOpcode operation;
    C79CRTOpcodeType type;

    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    switch (severity) {
        case C79CRT_SEVERITY_OK: type = C79CRT_OP_STATUS_OK; break;
        case C79CRT_SEVERITY_WARNING: type = C79CRT_OP_STATUS_WARN; break;
        case C79CRT_SEVERITY_ERROR:
        case C79CRT_SEVERITY_CRITICAL:
            type = C79CRT_OP_STATUS_FAIL;
            break;
        default:
            return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, type);
    if (severity == C79CRT_SEVERITY_CRITICAL) {
        operation.flags = C79CRT_OP_FLAG_CRITICAL;
    }
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_bell(C79CRTDisplay *display)
{
    return enqueue_simple(display, C79CRT_OP_BELL);
}

C79CRTStatus c79crt_display_audio_cue(
    C79CRTDisplay *display,
    C79CRTAudioCue cue
)
{
    C79CRTOpcode operation;
    if (display == NULL || cue <= C79CRT_AUDIO_NONE ||
        cue >= C79CRT_AUDIO_CUE_COUNT) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    opcode_init(&operation, C79CRT_OP_AUDIO_CUE);
    operation.audio_cue_id = (uint8_t)cue;
    return c79crt_opcode_queue_push(display->queue, &operation);
}

C79CRTStatus c79crt_display_enter_input(C79CRTDisplay *display)
{
    return enqueue_simple(display, C79CRT_OP_ENTER_INPUT_MODE);
}

C79CRTStatus c79crt_display_leave_input(C79CRTDisplay *display)
{
    return enqueue_simple(display, C79CRT_OP_LEAVE_INPUT_MODE);
}

C79CRTStatus c79crt_display_update(
    C79CRTDisplay *display,
    uint32_t delta_ms,
    uint64_t now_ms
)
{
    if (display == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return c79crt_runtime_update(display->runtime, delta_ms, now_ms);
}

int c79crt_display_is_idle(const C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_runtime_is_idle(display->runtime) : 0;
}

int c79crt_display_input_mode(const C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_runtime_input_mode(display->runtime) : 0;
}

size_t c79crt_display_queue_depth(const C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_opcode_queue_count(display->queue) : 0U;
}

int c79crt_display_take_bell(C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_runtime_take_bell(display->runtime) : 0;
}

C79CRTAudioCue c79crt_display_take_audio_cue(C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_runtime_take_audio_cue(display->runtime) : C79CRT_AUDIO_NONE;
}

int c79crt_display_take_critical_event(C79CRTDisplay *display)
{
    return display != NULL ?
        c79crt_runtime_take_critical_event(display->runtime) : 0;
}

const C79CRTScreen *c79crt_display_screen(const C79CRTDisplay *display)
{
    return display != NULL ? display->screen : NULL;
}

C79CRTScreen *c79crt_display_screen_internal(C79CRTDisplay *display)
{
    return display != NULL ? display->screen : NULL;
}

const C79CRTProfile *c79crt_display_profile(const C79CRTDisplay *display)
{
    return display != NULL ? display->profile : NULL;
}
