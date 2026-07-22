#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_v3_client.h"

#include <stdlib.h>
#include <string.h>

#define V3_CLIENT_BUFFER_SIZE 1024U

struct C79CRTPipeV3Client {
    HANDLE pipe;
};

static C79CRTStatus write_message(
    HANDLE pipe,
    const C79CRTPipeV3Message *message
)
{
    uint8_t bytes[V3_CLIENT_BUFFER_SIZE];
    size_t length;
    DWORD written;
    C79CRTStatus status = c79crt_pipe_v3_encode(
        message, bytes, sizeof(bytes), &length
    );
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (!WriteFile(pipe, bytes, (DWORD)length, &written, NULL) ||
        written != (DWORD)length) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_v3_client_connect(
    const char *pipe_name,
    uint32_t timeout_ms,
    C79CRTPipeV3Client **out_client
)
{
    const char *name = pipe_name != NULL ?
        pipe_name : C79CRT_PIPE_V3_DEFAULT_NAME;
    C79CRTPipeV3Client *client;
    C79CRTPipeV3Message hello;
    C79CRTPipeV3Message reply;
    uint8_t reply_bytes[V3_CLIENT_BUFFER_SIZE];
    DWORD mode = PIPE_READMODE_MESSAGE;
    DWORD reply_length = 0U;
    C79CRTStatus status;

    if (out_client == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_client = NULL;
    if (!WaitNamedPipeA(name, timeout_ms)) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    client = (C79CRTPipeV3Client *)calloc(1U, sizeof(*client));
    if (client == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    client->pipe = CreateFileA(
        name,
        GENERIC_READ | GENERIC_WRITE,
        0U,
        NULL,
        OPEN_EXISTING,
        0U,
        NULL
    );
    if (client->pipe == INVALID_HANDLE_VALUE ||
        !SetNamedPipeHandleState(client->pipe, &mode, NULL, NULL)) {
        if (client->pipe != INVALID_HANDLE_VALUE) {
            CloseHandle(client->pipe);
        }
        free(client);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    memset(&hello, 0, sizeof(hello));
    hello.type = C79CRT_V3_HELLO;
    hello.color = C79CRT_COLOR_DEFAULT_TEXT;
    hello.severity = C79CRT_SEVERITY_OK;
    status = c79crt_pipe_v3_message_set_text(&hello, "generic-host");
    if (status == C79CRT_STATUS_OK) {
        status = write_message(client->pipe, &hello);
    }
    if (status == C79CRT_STATUS_OK) {
        if (!ReadFile(
                client->pipe,
                reply_bytes,
                sizeof(reply_bytes),
                &reply_length,
                NULL
            )) {
            status = C79CRT_STATUS_PLATFORM_FAILURE;
        } else {
            status = c79crt_pipe_v3_decode(
                reply_bytes, (size_t)reply_length, &reply
            );
            if (status == C79CRT_STATUS_OK &&
                reply.type != C79CRT_V3_READY) {
                status = C79CRT_STATUS_ABI_MISMATCH;
            }
        }
    }
    if (status == C79CRT_STATUS_OK) {
        /*
         * c79crt_pipe_v3_client_poll() already uses PeekNamedPipe before it
         * reads, so it does not need PIPE_NOWAIT.  PIPE_NOWAIT applies to the
         * duplex handle rather than merely to poll(), and can make a normal
         * host-to-terminal WriteFile fail while the server has not reached
         * its next ReadFile yet.  Keep message boundaries, but leave writes
         * in the normal blocking mode.
         */
        mode = PIPE_READMODE_MESSAGE;
        if (!SetNamedPipeHandleState(client->pipe, &mode, NULL, NULL)) {
            status = C79CRT_STATUS_PLATFORM_FAILURE;
        }
    }
    if (status != C79CRT_STATUS_OK) {
        CloseHandle(client->pipe);
        free(client);
        return status;
    }
    *out_client = client;
    return C79CRT_STATUS_OK;
}

void c79crt_pipe_v3_client_destroy(C79CRTPipeV3Client *client)
{
    if (client != NULL) {
        if (client->pipe != INVALID_HANDLE_VALUE) {
            CloseHandle(client->pipe);
        }
        free(client);
    }
}

C79CRTStatus c79crt_pipe_v3_client_send(
    C79CRTPipeV3Client *client,
    const C79CRTPipeV3Message *message
)
{
    if (client == NULL || message == NULL ||
        client->pipe == INVALID_HANDLE_VALUE ||
        !c79crt_pipe_v3_type_is_host_to_terminal(message->type)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return write_message(client->pipe, message);
}

C79CRTStatus c79crt_pipe_v3_client_poll(
    C79CRTPipeV3Client *client,
    C79CRTPipeV3Message *out_message,
    int *out_has_message
)
{
    uint8_t bytes[V3_CLIENT_BUFFER_SIZE];
    DWORD available = 0U;
    DWORD read = 0U;
    C79CRTStatus status;
    if (client == NULL || out_message == NULL || out_has_message == NULL ||
        client->pipe == INVALID_HANDLE_VALUE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_has_message = 0;
    if (!PeekNamedPipe(
            client->pipe, NULL, 0U, NULL, &available, NULL
        )) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    if (available == 0U) {
        return C79CRT_STATUS_OK;
    }
    if (!ReadFile(
            client->pipe, bytes, sizeof(bytes), &read, NULL
        )) {
        DWORD error = GetLastError();
        return error == ERROR_NO_DATA ? C79CRT_STATUS_OK :
            C79CRT_STATUS_PLATFORM_FAILURE;
    }
    status = c79crt_pipe_v3_decode(bytes, (size_t)read, out_message);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (!c79crt_pipe_v3_type_is_terminal_to_host(out_message->type)) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    *out_has_message = 1;
    return C79CRT_STATUS_OK;
}

int c79crt_pipe_v3_client_is_alive(const C79CRTPipeV3Client *client)
{
    DWORD available;
    return client != NULL && client->pipe != INVALID_HANDLE_VALUE &&
        PeekNamedPipe(
            client->pipe, NULL, 0U, NULL, &available, NULL
        ) != FALSE;
}
