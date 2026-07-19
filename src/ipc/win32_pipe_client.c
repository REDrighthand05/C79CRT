#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_client.h"

#include <stdlib.h>
#include <string.h>

#define C79CRT_PIPE_CLIENT_BUFFER_SIZE 512U

struct C79CRTPipeClient {
    HANDLE pipe;
};

static C79CRTStatus write_message(
    HANDLE pipe,
    const C79CRTPipeMessage *message
)
{
    uint8_t bytes[C79CRT_PIPE_CLIENT_BUFFER_SIZE];
    size_t length;
    DWORD written;
    C79CRTStatus status = c79crt_pipe_encode(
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

C79CRTStatus c79crt_pipe_client_connect(
    const char *pipe_name,
    uint32_t timeout_ms,
    C79CRTPipeClient **out_client
)
{
    const char *name = pipe_name != NULL ?
        pipe_name : C79CRT_PIPE_DEFAULT_NAME;
    C79CRTPipeClient *client;
    C79CRTPipeMessage message;
    C79CRTPipeMessage reply;
    uint8_t reply_bytes[C79CRT_PIPE_CLIENT_BUFFER_SIZE];
    DWORD mode = PIPE_READMODE_MESSAGE;
    DWORD reply_length;
    C79CRTStatus status;

    if (out_client == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_client = NULL;
    if (!WaitNamedPipeA(name, timeout_ms)) {
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    client = (C79CRTPipeClient *)calloc(1U, sizeof(*client));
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

    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_HELLO;
    status = write_message(client->pipe, &message);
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
            status = c79crt_pipe_decode(
                reply_bytes, (size_t)reply_length, &reply
            );
            if (status == C79CRT_STATUS_OK &&
                reply.type != C79CRT_PIPE_MESSAGE_ACK) {
                status = C79CRT_STATUS_ABI_MISMATCH;
            }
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

void c79crt_pipe_client_destroy(C79CRTPipeClient *client)
{
    if (client != NULL) {
        if (client->pipe != INVALID_HANDLE_VALUE) {
            C79CRTPipeMessage close_message;
            memset(&close_message, 0, sizeof(close_message));
            close_message.type = C79CRT_PIPE_MESSAGE_CLOSE;
            (void)write_message(client->pipe, &close_message);
            CloseHandle(client->pipe);
        }
        free(client);
    }
}

C79CRTStatus c79crt_pipe_client_send(
    C79CRTPipeClient *client,
    const C79CRTPipeMessage *message
)
{
    if (client == NULL || message == NULL ||
        client->pipe == INVALID_HANDLE_VALUE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return write_message(client->pipe, message);
}

int c79crt_pipe_client_is_alive(const C79CRTPipeClient *client)
{
    DWORD available;
    if (client == NULL || client->pipe == INVALID_HANDLE_VALUE) {
        return 0;
    }
    return PeekNamedPipe(
        client->pipe, NULL, 0U, NULL, &available, NULL
    ) != FALSE;
}
