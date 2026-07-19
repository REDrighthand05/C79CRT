#include "c79crt/input.h"

#include <string.h>

void c79crt_input_line_init(C79CRTInputLine *editor)
{
    if (editor != NULL) {
        memset(editor, 0, sizeof(*editor));
    }
}

C79CRTStatus c79crt_input_line_begin(
    C79CRTInputLine *editor,
    C79CRTScreen *screen
)
{
    if (editor == NULL || screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    editor->length = 0U;
    editor->buffer[0] = '\0';
    editor->origin_x = c79crt_screen_cursor_x(screen);
    editor->origin_y = c79crt_screen_cursor_y(screen);
    editor->active = 1;
    return c79crt_screen_set_style(
        screen,
        C79CRT_COLOR_INPUT,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
}

C79CRTStatus c79crt_input_line_cancel(
    C79CRTInputLine *editor,
    C79CRTScreen *screen,
    uint64_t now_ms
)
{
    size_t index;
    C79CRTStatus status;

    if (editor == NULL || screen == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    status = c79crt_screen_set_style(
        screen,
        C79CRT_COLOR_INPUT,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    for (index = 0U; status == C79CRT_STATUS_OK &&
         index < editor->length; ++index) {
        status = c79crt_screen_set_cursor(
            screen, editor->origin_x + index, editor->origin_y
        );
        if (status == C79CRT_STATUS_OK) {
            status = c79crt_screen_put_char(screen, (uint8_t)' ', now_ms);
        }
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_screen_set_cursor(
            screen, editor->origin_x, editor->origin_y
        );
    }
    editor->length = 0U;
    editor->buffer[0] = '\0';
    return status;
}

C79CRTStatus c79crt_input_line_handle(
    C79CRTInputLine *editor,
    C79CRTScreen *screen,
    uint8_t character,
    uint64_t now_ms,
    char *out_command,
    size_t out_capacity,
    int *out_submitted
)
{
    C79CRTStatus status;

    if (editor == NULL || screen == NULL || out_command == NULL ||
        out_capacity == 0U || out_submitted == NULL || !editor->active) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_submitted = 0;
    out_command[0] = '\0';

    if (character == 27U) {
        return c79crt_input_line_cancel(editor, screen, now_ms);
    }
    if (character == 8U) {
        if (editor->length == 0U) {
            return C79CRT_STATUS_OK;
        }
        --editor->length;
        editor->buffer[editor->length] = '\0';
        status = c79crt_screen_set_cursor(
            screen,
            editor->origin_x + editor->length,
            editor->origin_y
        );
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
        status = c79crt_screen_put_char(screen, (uint8_t)' ', now_ms);
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
        return c79crt_screen_set_cursor(
            screen,
            editor->origin_x + editor->length,
            editor->origin_y
        );
    }
    if (character == 13U || character == 10U) {
        if (editor->length + 1U > out_capacity) {
            return C79CRT_STATUS_TEXT_TOO_LONG;
        }
        memcpy(out_command, editor->buffer, editor->length + 1U);
        editor->active = 0;
        *out_submitted = 1;
        (void)c79crt_screen_set_style(
            screen,
            C79CRT_COLOR_DEFAULT_TEXT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
        return c79crt_screen_newline(screen, now_ms);
    }
    if (character < 32U || character > 126U) {
        return C79CRT_STATUS_OK;
    }
    if (editor->length + 1U >= C79CRT_INPUT_CAPACITY ||
        editor->origin_x + editor->length + 1U >=
            c79crt_screen_width(screen)) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }

    editor->buffer[editor->length++] = (char)character;
    editor->buffer[editor->length] = '\0';
    return c79crt_screen_put_char(screen, character, now_ms);
}
