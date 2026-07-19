#include "test_shell.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static C79CRTStatus write_line(
    C79CRTDisplay *display,
    C79CRTColor color,
    const char *text
)
{
    C79CRTStatus status;
    status = c79crt_display_set_style(
        display, color, C79CRT_COLOR_BACKGROUND, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, text);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(display);
    }
    return status;
}

static void normalize_command(const char *input, char output[64])
{
    size_t start = 0U;
    size_t length;
    size_t index;

    while (input[start] == ' ' || input[start] == '\t') {
        ++start;
    }
    length = strlen(input + start);
    while (length > 0U &&
        (input[start + length - 1U] == ' ' ||
         input[start + length - 1U] == '\t')) {
        --length;
    }
    if (length > 63U) {
        length = 63U;
    }
    for (index = 0U; index < length; ++index) {
        output[index] = (char)tolower((unsigned char)input[start + index]);
    }
    output[length] = '\0';
}

C79CRTStatus c79crt_shell_enqueue_prompt(C79CRTDisplay *display)
{
    C79CRTStatus status;
    status = c79crt_display_set_style(
        display, C79CRT_COLOR_INPUT, C79CRT_COLOR_BACKGROUND, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, "> ");
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(display);
    }
    return status;
}

C79CRTStatus c79crt_shell_execute(
    C79CRTDisplay *display,
    const char *command,
    C79CRTShellAction *out_action
)
{
    char normalized[64];
    char line[160];
    const C79CRTProfile *profile;

    if (display == NULL || command == NULL || out_action == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_action = C79CRT_SHELL_ACTION_NONE;
    normalize_command(command, normalized);
    profile = c79crt_display_profile(display);

    if (normalized[0] == '\0') {
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "help") == 0) {
        if (write_line(
                display, C79CRT_COLOR_DEFAULT_TEXT,
                "COMMANDS: HELP CLEAR STATUS WARN FAIL MEMORY REBOOT PROFILE C79 REFERENCE EXIT"
            ) != C79CRT_STATUS_OK ||
            write_line(
                display, C79CRT_COLOR_DIM_TEXT,
                "F5 REBOOTS / F11 TOGGLES FULLSCREEN / ESC CLEARS INPUT"
            ) != C79CRT_STATUS_OK) {
            return C79CRT_STATUS_QUEUE_FULL;
        }
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "clear") == 0) {
        return c79crt_display_clear(display);
    }
    if (strcmp(normalized, "status") == 0) {
        (void)snprintf(
            line, sizeof(line),
            "RUNTIME IDLE=%s  QUEUE=%lu  INPUT=%s",
            c79crt_display_is_idle(display) ? "YES" : "NO",
            (unsigned long)c79crt_display_queue_depth(display),
            c79crt_display_input_mode(display) ? "ON" : "OFF"
        );
        return write_line(display, C79CRT_COLOR_SUCCESS, line);
    }
    if (strcmp(normalized, "warn") == 0) {
        if (write_line(
                display, C79CRT_COLOR_DIM_TEXT,
                "TEST FIXTURE: SIMULATED RECOVERABLE WARNING"
            ) != C79CRT_STATUS_OK ||
            write_line(
                display, C79CRT_COLOR_WARNING,
                "CARRIER LEVEL UNSTABLE [ WARN ]"
            ) != C79CRT_STATUS_OK) {
            return C79CRT_STATUS_QUEUE_FULL;
        }
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "fail") == 0) {
        if (write_line(
                display, C79CRT_COLOR_DIM_TEXT,
                "TEST FIXTURE: SIMULATED CRITICAL FAILURE"
            ) != C79CRT_STATUS_OK ||
            c79crt_display_set_style(
                display,
                C79CRT_COLOR_CRITICAL,
                C79CRT_COLOR_BACKGROUND,
                C79CRT_CELL_BRIGHT
            ) != C79CRT_STATUS_OK ||
            c79crt_display_write(
                display, "HOST LINK LOST "
            ) != C79CRT_STATUS_OK ||
            c79crt_display_status(
                display, C79CRT_SEVERITY_CRITICAL
            ) != C79CRT_STATUS_OK ||
            c79crt_display_bell(display) != C79CRT_STATUS_OK ||
            c79crt_display_newline(display) != C79CRT_STATUS_OK) {
            return C79CRT_STATUS_QUEUE_FULL;
        }
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "memory") == 0) {
        size_t cells = profile->columns * profile->rows;
        (void)snprintf(
            line, sizeof(line),
            "SCREEN=%lux%lu  CELLS=%lu  MODEL_BYTES=%lu",
            (unsigned long)profile->columns,
            (unsigned long)profile->rows,
            (unsigned long)cells,
            (unsigned long)(cells * sizeof(C79CRTCell))
        );
        return write_line(display, C79CRT_COLOR_DEFAULT_TEXT, line);
    }
    if (strcmp(normalized, "reboot") == 0) {
        *out_action = C79CRT_SHELL_ACTION_REBOOT;
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "profile") == 0) {
        *out_action = C79CRT_SHELL_ACTION_TOGGLE_PROFILE;
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "c79") == 0) {
        *out_action = C79CRT_SHELL_ACTION_SELECT_C79_SCENE;
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "reference") == 0) {
        *out_action = C79CRT_SHELL_ACTION_SELECT_REFERENCE_SCENE;
        return C79CRT_STATUS_OK;
    }
    if (strcmp(normalized, "exit") == 0) {
        *out_action = C79CRT_SHELL_ACTION_EXIT;
        return C79CRT_STATUS_OK;
    }

    (void)snprintf(
        line, sizeof(line), "UNKNOWN COMMAND: %.63s", normalized
    );
    return write_line(display, C79CRT_COLOR_ERROR, line);
}
