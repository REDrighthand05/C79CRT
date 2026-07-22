#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_v3_client.h"
#include "win32_pipe_v3_server.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *pipe_name;
    volatile LONG connected;
    volatile LONG saw_capabilities;
    volatile LONG saw_command;
    volatile LONG failed;
} ClientState;

static DWORD WINAPI client_thread(void *context)
{
    ClientState *state = (ClientState *)context;
    C79CRTPipeV3Client *client = NULL;
    C79CRTPipeV3Message message;
    unsigned int attempt;
    if (c79crt_pipe_v3_client_connect(
            state->pipe_name, 2000U, &client
        ) != C79CRT_STATUS_OK) {
        InterlockedExchange(&state->failed, 1L);
        return 1U;
    }
    InterlockedExchange(&state->connected, 1L);
    for (attempt = 0U; attempt < 200U; ++attempt) {
        int has_message = 0;
        if (c79crt_pipe_v3_client_poll(
                client, &message, &has_message
            ) != C79CRT_STATUS_OK) {
            InterlockedExchange(&state->failed, 1L);
            c79crt_pipe_v3_client_destroy(client);
            return 1U;
        }
        if (has_message && message.type == C79CRT_V3_CAPABILITIES) {
            InterlockedExchange(&state->saw_capabilities, 1L);
            break;
        }
        Sleep(5U);
    }
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_V3_TEXT;
    message.color = C79CRT_COLOR_SUCCESS;
    message.severity = C79CRT_SEVERITY_OK;
    (void)c79crt_pipe_v3_message_set_text(&message, "host online");
    if (c79crt_pipe_v3_client_send(client, &message) !=
        C79CRT_STATUS_OK) {
        InterlockedExchange(&state->failed, 1L);
    }
    for (attempt = 0U; attempt < 200U && !state->failed; ++attempt) {
        int has_message = 0;
        if (c79crt_pipe_v3_client_poll(
                client, &message, &has_message
            ) != C79CRT_STATUS_OK) {
            InterlockedExchange(&state->failed, 1L);
            break;
        }
        if (has_message && message.type == C79CRT_V3_COMMAND_SUBMITTED &&
            strcmp(message.text, "status") == 0) {
            InterlockedExchange(&state->saw_command, 1L);
            break;
        }
        Sleep(5U);
    }
    c79crt_pipe_v3_client_destroy(client);
    return state->failed ? 1U : 0U;
}

int main(void)
{
    const char *pipe_name = "\\\\.\\pipe\\c79crt-v3-test-authentic";
    C79CRTPipeV3Server *server = NULL;
    C79CRTPipeV3Message message;
    ClientState state;
    HANDLE thread;
    unsigned int attempt;
    int saw_text = 0;
    int saw_implicit_close = 0;
    int passed = 1;

    memset(&state, 0, sizeof(state));
    state.pipe_name = pipe_name;
    if (c79crt_pipe_v3_server_create(pipe_name, &server) !=
        C79CRT_STATUS_OK) {
        (void)fputs("FAIL: create v3 server with local ACL\n", stderr);
        return 1;
    }
    thread = CreateThread(NULL, 0U, client_thread, &state, 0U, NULL);
    if (thread == NULL) {
        c79crt_pipe_v3_server_destroy(server);
        return 1;
    }
    for (attempt = 0U; attempt < 400U && !state.failed; ++attempt) {
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_v3_server_poll(
            server, &message, &has_message
        );
        if (status != C79CRT_STATUS_OK) {
            state.failed = 1L;
            break;
        }
        if (has_message && message.type == C79CRT_V3_TEXT &&
            strcmp(message.text, "host online") == 0) {
            saw_text = 1;
            memset(&message, 0, sizeof(message));
            message.type = C79CRT_V3_COMMAND_SUBMITTED;
            message.request_id = 9U;
            message.color = C79CRT_COLOR_INPUT;
            message.severity = C79CRT_SEVERITY_OK;
            (void)c79crt_pipe_v3_message_set_text(&message, "status");
            if (c79crt_pipe_v3_server_send(server, &message) !=
                C79CRT_STATUS_OK) {
                state.failed = 1L;
            }
        }
        if (state.saw_command) {
            break;
        }
        Sleep(5U);
    }
    (void)WaitForSingleObject(thread, 2000U);
    CloseHandle(thread);
    for (attempt = 0U; attempt < 200U; ++attempt) {
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_v3_server_poll(
            server, &message, &has_message
        );
        if (status != C79CRT_STATUS_OK) {
            state.failed = 1L;
            break;
        }
        if (has_message && message.type == C79CRT_V3_CLOSE) {
            saw_implicit_close = 1;
        }
        if (!c79crt_pipe_v3_server_connected(server)) {
            break;
        }
        Sleep(5U);
    }
    passed &= state.failed == 0L;
    passed &= state.connected != 0L;
    passed &= state.saw_capabilities != 0L;
    passed &= saw_text;
    passed &= state.saw_command != 0L;
    passed &= saw_implicit_close == 0;
    passed &= !c79crt_pipe_v3_server_connected(server);
    c79crt_pipe_v3_server_destroy(server);
    if (!passed) {
        (void)fprintf(
            stderr,
            "FAIL: connected=%ld caps=%ld text=%d command=%ld "
            "implicit_close=%d failed=%ld\n",
            state.connected,
            state.saw_capabilities,
            saw_text,
            state.saw_command,
            saw_implicit_close,
            state.failed
        );
        return 1;
    }
    (void)puts(
        "PASS: Pipe v3 ACL, duplex I/O, and disconnect/close separation"
    );
    return 0;
}
