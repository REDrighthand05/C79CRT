#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_client.h"
#include "c79crt/status.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile LONG stop_requested = 0;

static BOOL WINAPI handle_console_signal(DWORD signal)
{
    if (signal == CTRL_C_EVENT || signal == CTRL_BREAK_EVENT ||
        signal == CTRL_CLOSE_EVENT) {
        InterlockedExchange(&stop_requested, 1L);
        return TRUE;
    }
    return FALSE;
}

static C79CRTStatus send_control(
    C79CRTPipeClient *client,
    C79CRTPipeMessageType type
)
{
    C79CRTPipeMessage message;
    memset(&message, 0, sizeof(message));
    message.type = type;
    return c79crt_pipe_client_send(client, &message);
}

static C79CRTStatus send_text(
    C79CRTPipeClient *client,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
)
{
    C79CRTPipeMessage message;
    size_t length = strlen(text);
    if (length > C79CRT_PIPE_TEXT_MAX) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_TEXT;
    message.color = color;
    message.interval_ms = interval_ms;
    message.text_length = (uint16_t)length;
    memcpy(message.text, text, length + 1U);
    return c79crt_pipe_client_send(client, &message);
}

static C79CRTStatus send_snapshot(
    C79CRTPipeClient *client,
    unsigned long session
)
{
    char session_line[96];
    int written;
    C79CRTStatus status = send_control(
        client, C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN
    );
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client,
            C79CRT_COLOR_DEFAULT_TEXT,
            "C79D HOST STATE SNAPSHOT",
            12U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client,
            C79CRT_COLOR_SUCCESS,
            "CORE_INITIALIZED: c79d runtime [ OK ]",
            8U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client,
            C79CRT_COLOR_SUCCESS,
            "MODULE_LOADED: named-pipe transport [ OK ]",
            8U
        );
    }
    written = snprintf(
        session_line,
        sizeof(session_line),
        "RESOURCE_STATUS: display session %lu",
        session
    );
    if (status == C79CRT_STATUS_OK &&
        (written < 0 || (size_t)written >= sizeof(session_line))) {
        status = C79CRT_STATUS_INTERNAL_INVARIANT;
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client, C79CRT_COLOR_DIM_TEXT, session_line, 6U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client,
            C79CRT_COLOR_DEFAULT_TEXT,
            "TASK_PROGRESS: host idle 100%",
            6U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_text(
            client,
            C79CRT_COLOR_SUCCESS,
            "Ready to receive.",
            10U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_control(
            client, C79CRT_PIPE_MESSAGE_SNAPSHOT_END
        );
    }
    return status;
}

static int duration_elapsed(DWORD started, DWORD duration_ms)
{
    return duration_ms != 0U && GetTickCount() - started >= duration_ms;
}

int main(int argc, char **argv)
{
    int once = 0;
    DWORD duration_ms = 0U;
    DWORD started = GetTickCount();
    unsigned long sessions = 0U;
    int index;

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--once") == 0) {
            once = 1;
        } else if (strcmp(argv[index], "--run-for-ms") == 0 &&
                   index + 1 < argc) {
            char *end = NULL;
            unsigned long value = strtoul(argv[++index], &end, 10);
            if (end == NULL || *end != '\0' || value == 0U ||
                value > 86400000UL) {
                (void)fprintf(stderr, "invalid --run-for-ms value\n");
                return 2;
            }
            duration_ms = (DWORD)value;
        } else {
            (void)fprintf(
                stderr, "usage: c79d [--once] [--run-for-ms N]\n"
            );
            return 2;
        }
    }

    (void)SetConsoleCtrlHandler(handle_console_signal, TRUE);
    (void)puts("c79d host started; waiting for C79 CRT protocol v2");
    while (InterlockedCompareExchange(
               &stop_requested, 0L, 0L
           ) == 0L && !duration_elapsed(started, duration_ms)) {
        C79CRTPipeClient *client = NULL;
        C79CRTStatus status = c79crt_pipe_client_connect(
            NULL, 250U, &client
        );
        if (status != C79CRT_STATUS_OK) {
            Sleep(100U);
            continue;
        }
        ++sessions;
        status = send_snapshot(client, sessions);
        if (status == C79CRT_STATUS_OK) {
            (void)printf("snapshot sent for display session %lu\n", sessions);
            (void)fflush(stdout);
        }
        if (once) {
            c79crt_pipe_client_destroy(client);
            return status == C79CRT_STATUS_OK ? 0 : 1;
        }
        while (status == C79CRT_STATUS_OK &&
               c79crt_pipe_client_is_alive(client) &&
               InterlockedCompareExchange(
                   &stop_requested, 0L, 0L
               ) == 0L && !duration_elapsed(started, duration_ms)) {
            Sleep(100U);
        }
        c79crt_pipe_client_destroy(client);
        if (status != C79CRT_STATUS_OK) {
            (void)fprintf(
                stderr,
                "snapshot failed: %s; reconnecting\n",
                c79crt_status_string(status)
            );
        } else if (!duration_elapsed(started, duration_ms)) {
            (void)puts("display disconnected; waiting to reconnect");
            (void)fflush(stdout);
        }
    }
    (void)printf("c79d stopped after %lu display session(s)\n", sessions);
    return sessions > 0U ? 0 : 1;
}
