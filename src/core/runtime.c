#include "c79crt/runtime.h"

#include <stdlib.h>
#include <string.h>

struct C79CRTRuntime {
    C79CRTScreen *screen;
    C79CRTOpcodeQueue *queue;
    C79CRTOpcode current;
    C79CRTRuntimeState state;
    C79CRTStatus last_error;
    size_t text_index;
    uint32_t elapsed_ms;
    int has_current;
    int input_mode;
    int bell_pending;
    C79CRTAudioCue audio_cue_pending;
    int critical_event_pending;
};

static void runtime_complete_current(C79CRTRuntime *runtime)
{
    runtime->has_current = 0;
    runtime->text_index = 0U;
    runtime->elapsed_ms = 0U;
    runtime->state = runtime->input_mode ?
        C79CRT_RUNTIME_INPUT_MODE : C79CRT_RUNTIME_IDLE;
}

static C79CRTStatus runtime_status_token(
    C79CRTRuntime *runtime,
    C79CRTColor color,
    const char *token,
    uint64_t now_ms
)
{
    C79CRTStatus status;
    status = c79crt_screen_set_style(
        runtime->screen,
        color,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_screen_write(runtime->screen, token, now_ms);
    }
    (void)c79crt_screen_set_style(
        runtime->screen,
        C79CRT_COLOR_DEFAULT_TEXT,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    return status;
}

static C79CRTStatus runtime_execute_immediate(
    C79CRTRuntime *runtime,
    uint64_t now_ms
)
{
    C79CRTOpcode *op = &runtime->current;

    switch ((C79CRTOpcodeType)op->type) {
        case C79CRT_OP_CLEAR_SCREEN:
            return c79crt_screen_clear(
                runtime->screen,
                (C79CRTColor)op->foreground,
                (C79CRTColor)op->background,
                now_ms
            );
        case C79CRT_OP_SET_CURSOR:
            return c79crt_screen_set_cursor(runtime->screen, op->x, op->y);
        case C79CRT_OP_SET_STYLE:
            return c79crt_screen_set_style(
                runtime->screen,
                (C79CRTColor)op->foreground,
                (C79CRTColor)op->background,
                op->attributes
            );
        case C79CRT_OP_PUT_CHAR:
            return c79crt_screen_put_char(
                runtime->screen,
                (uint8_t)op->text[0],
                now_ms
            );
        case C79CRT_OP_NEWLINE:
            return c79crt_screen_newline(runtime->screen, now_ms);
        case C79CRT_OP_STATUS_OK:
            return runtime_status_token(
                runtime, C79CRT_COLOR_SUCCESS, "[ OK ]  ", now_ms
            );
        case C79CRT_OP_STATUS_WARN:
            return runtime_status_token(
                runtime, C79CRT_COLOR_WARNING, "[ WARN ]", now_ms
            );
        case C79CRT_OP_STATUS_FAIL:
            if ((op->flags & C79CRT_OP_FLAG_CRITICAL) != 0U) {
                runtime->critical_event_pending = 1;
            }
            return runtime_status_token(
                runtime,
                (op->flags & C79CRT_OP_FLAG_CRITICAL) != 0U ?
                    C79CRT_COLOR_CRITICAL : C79CRT_COLOR_ERROR,
                "[ FAIL ]",
                now_ms
            );
        case C79CRT_OP_BELL:
            runtime->bell_pending = 1;
            runtime->audio_cue_pending = C79CRT_AUDIO_CONFIRM;
            return C79CRT_STATUS_OK;
        case C79CRT_OP_AUDIO_CUE:
            if (op->audio_cue_id <= (uint8_t)C79CRT_AUDIO_NONE ||
                op->audio_cue_id >= (uint8_t)C79CRT_AUDIO_CUE_COUNT) {
                return C79CRT_STATUS_INVALID_OPCODE;
            }
            runtime->audio_cue_pending =
                (C79CRTAudioCue)op->audio_cue_id;
            return C79CRT_STATUS_OK;
        case C79CRT_OP_ENTER_INPUT_MODE:
            runtime->input_mode = 1;
            return C79CRT_STATUS_OK;
        case C79CRT_OP_LEAVE_INPUT_MODE:
            runtime->input_mode = 0;
            return C79CRT_STATUS_OK;
        case C79CRT_OP_FLUSH:
            return C79CRT_STATUS_OK;
        default:
            return C79CRT_STATUS_INVALID_OPCODE;
    }
}

C79CRTStatus c79crt_runtime_create(
    C79CRTScreen *screen,
    C79CRTOpcodeQueue *queue,
    C79CRTRuntime **out_runtime
)
{
    C79CRTRuntime *runtime;

    if (screen == NULL || queue == NULL || out_runtime == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_runtime = NULL;
    runtime = (C79CRTRuntime *)calloc(1U, sizeof(*runtime));
    if (runtime == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    runtime->screen = screen;
    runtime->queue = queue;
    runtime->state = C79CRT_RUNTIME_IDLE;
    runtime->last_error = C79CRT_STATUS_OK;
    *out_runtime = runtime;
    return C79CRT_STATUS_OK;
}

void c79crt_runtime_destroy(C79CRTRuntime *runtime)
{
    free(runtime);
}

void c79crt_runtime_reset(C79CRTRuntime *runtime)
{
    if (runtime != NULL) {
        runtime->has_current = 0;
        runtime->input_mode = 0;
        runtime->bell_pending = 0;
        runtime->audio_cue_pending = C79CRT_AUDIO_NONE;
        runtime->critical_event_pending = 0;
        runtime->text_index = 0U;
        runtime->elapsed_ms = 0U;
        runtime->last_error = C79CRT_STATUS_OK;
        runtime->state = C79CRT_RUNTIME_IDLE;
    }
}

C79CRTStatus c79crt_runtime_update(
    C79CRTRuntime *runtime,
    uint32_t delta_ms,
    uint64_t now_ms
)
{
    uint32_t remaining_ms;
    unsigned int guard = 0U;

    if (runtime == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (runtime->state == C79CRT_RUNTIME_ERROR) {
        return runtime->last_error;
    }

    remaining_ms = delta_ms > 250U ? 250U : delta_ms;
    while (guard++ < 1024U) {
        C79CRTStatus status;

        if (!runtime->has_current) {
            status = c79crt_opcode_queue_pop(runtime->queue, &runtime->current);
            if (status == C79CRT_STATUS_QUEUE_EMPTY) {
                runtime->state = runtime->input_mode ?
                    C79CRT_RUNTIME_INPUT_MODE : C79CRT_RUNTIME_IDLE;
                return C79CRT_STATUS_OK;
            }
            if (status != C79CRT_STATUS_OK) {
                runtime->state = C79CRT_RUNTIME_ERROR;
                runtime->last_error = status;
                return status;
            }
            runtime->has_current = 1;
            runtime->text_index = 0U;
            runtime->elapsed_ms = 0U;
            runtime->state = C79CRT_RUNTIME_EXECUTING;
        }

        if (runtime->current.type == (uint16_t)C79CRT_OP_WRITE_TEXT) {
            uint32_t interval = runtime->current.interval_ms;

            runtime->state = C79CRT_RUNTIME_TYPING;
            if (runtime->current.text_length == 0U) {
                runtime_complete_current(runtime);
                continue;
            }
            if (interval == 0U) {
                status = c79crt_screen_write(
                    runtime->screen,
                    runtime->current.text,
                    now_ms
                );
                if (status != C79CRT_STATUS_OK) {
                    runtime->state = C79CRT_RUNTIME_ERROR;
                    runtime->last_error = status;
                    return status;
                }
                runtime_complete_current(runtime);
                continue;
            }
            if (runtime->elapsed_ms + remaining_ms < interval) {
                runtime->elapsed_ms += remaining_ms;
                return C79CRT_STATUS_OK;
            }
            remaining_ms -= interval - runtime->elapsed_ms;
            runtime->elapsed_ms = 0U;
            status = c79crt_screen_put_char(
                runtime->screen,
                (uint8_t)runtime->current.text[runtime->text_index],
                now_ms
            );
            if (status != C79CRT_STATUS_OK) {
                runtime->state = C79CRT_RUNTIME_ERROR;
                runtime->last_error = status;
                return status;
            }
            ++runtime->text_index;
            if (runtime->text_index >= runtime->current.text_length) {
                runtime_complete_current(runtime);
                continue;
            }
            if (remaining_ms == 0U) {
                return C79CRT_STATUS_OK;
            }
            continue;
        }

        if (runtime->current.type == (uint16_t)C79CRT_OP_WAIT) {
            runtime->state = C79CRT_RUNTIME_WAITING;
            if (runtime->elapsed_ms + remaining_ms <
                runtime->current.duration_ms) {
                runtime->elapsed_ms += remaining_ms;
                return C79CRT_STATUS_OK;
            }
            if (runtime->current.duration_ms > runtime->elapsed_ms) {
                remaining_ms -= runtime->current.duration_ms -
                    runtime->elapsed_ms;
            }
            runtime_complete_current(runtime);
            continue;
        }

        status = runtime_execute_immediate(runtime, now_ms);
        if (status != C79CRT_STATUS_OK) {
            runtime->state = C79CRT_RUNTIME_ERROR;
            runtime->last_error = status;
            return status;
        }
        runtime_complete_current(runtime);
    }

    runtime->state = C79CRT_RUNTIME_ERROR;
    runtime->last_error = C79CRT_STATUS_INTERNAL_INVARIANT;
    return runtime->last_error;
}

C79CRTRuntimeState c79crt_runtime_state(const C79CRTRuntime *runtime)
{
    return runtime != NULL ? runtime->state : C79CRT_RUNTIME_ERROR;
}

int c79crt_runtime_is_idle(const C79CRTRuntime *runtime)
{
    return runtime != NULL && !runtime->has_current &&
           c79crt_opcode_queue_count(runtime->queue) == 0U;
}

int c79crt_runtime_input_mode(const C79CRTRuntime *runtime)
{
    return runtime != NULL ? runtime->input_mode : 0;
}

int c79crt_runtime_take_bell(C79CRTRuntime *runtime)
{
    int value;
    if (runtime == NULL) {
        return 0;
    }
    value = runtime->bell_pending;
    runtime->bell_pending = 0;
    return value;
}

C79CRTAudioCue c79crt_runtime_take_audio_cue(C79CRTRuntime *runtime)
{
    C79CRTAudioCue value;
    if (runtime == NULL) {
        return C79CRT_AUDIO_NONE;
    }
    value = runtime->audio_cue_pending;
    runtime->audio_cue_pending = C79CRT_AUDIO_NONE;
    return value;
}

int c79crt_runtime_take_critical_event(C79CRTRuntime *runtime)
{
    int value;
    if (runtime == NULL) {
        return 0;
    }
    value = runtime->critical_event_pending;
    runtime->critical_event_pending = 0;
    return value;
}

C79CRTStatus c79crt_runtime_last_error(const C79CRTRuntime *runtime)
{
    return runtime != NULL ?
        runtime->last_error : C79CRT_STATUS_INVALID_ARGUMENT;
}
