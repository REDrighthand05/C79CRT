#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "win32_pipe_server.h"

#include <stdlib.h>
#include <string.h>

#define PIPE_BUFFER_SIZE 512U

struct C79CRTPipeServer {
    HANDLE pipe;
    int connected;
    int handshaken;
};

static void reset_connection(C79CRTPipeServer *server)
{
    if (server != NULL && server->pipe != INVALID_HANDLE_VALUE) {
        (void)DisconnectNamedPipe(server->pipe);
        server->connected = 0;
        server->handshaken = 0;
    }
}

C79CRTStatus c79crt_pipe_server_create(
    const char *pipe_name,
    C79CRTPipeServer **out_server
)
{
    C79CRTPipeServer *server;
    const char *name = pipe_name != NULL ?
        pipe_name : C79CRT_PIPE_DEFAULT_NAME;

    if (out_server == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_server = NULL;
    server = (C79CRTPipeServer *)calloc(1U, sizeof(*server));
    if (server == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    server->pipe = CreateNamedPipeA(
        name,
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_NOWAIT,
        1U,
        PIPE_BUFFER_SIZE,
        PIPE_BUFFER_SIZE,
        0U,
        NULL
    );
    if (server->pipe == INVALID_HANDLE_VALUE) {
        free(server);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    *out_server = server;
    return C79CRT_STATUS_OK;
}

void c79crt_pipe_server_destroy(C79CRTPipeServer *server)
{
    if (server != NULL) {
        if (server->pipe != INVALID_HANDLE_VALUE) {
            reset_connection(server);
            CloseHandle(server->pipe);
        }
        free(server);
    }
}

static C79CRTStatus send_ack(C79CRTPipeServer *server)
{
    C79CRTPipeMessage ack;
    uint8_t bytes[64];
    size_t length;
    DWORD written;
    C79CRTStatus status;

    memset(&ack, 0, sizeof(ack));
    ack.type = C79CRT_PIPE_MESSAGE_ACK;
    status = c79crt_pipe_encode(&ack, bytes, sizeof(bytes), &length);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (!WriteFile(
            server->pipe, bytes, (DWORD)length, &written, NULL
        ) || written != (DWORD)length) {
        reset_connection(server);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_server_poll(
    C79CRTPipeServer *server,
    C79CRTPipeMessage *out_message,
    int *out_has_message
)
{
    uint8_t bytes[PIPE_BUFFER_SIZE];
    DWORD bytes_read = 0U;
    BOOL result;
    DWORD error;
    C79CRTStatus status;

    if (server == NULL || out_message == NULL ||
        out_has_message == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_has_message = 0;
    if (!server->connected) {
        result = ConnectNamedPipe(server->pipe, NULL);
        if (result) {
            server->connected = 1;
        } else {
            error = GetLastError();
            if (error == ERROR_PIPE_CONNECTED) {
                server->connected = 1;
            } else if (error == ERROR_PIPE_LISTENING ||
                       error == ERROR_NO_DATA) {
                return C79CRT_STATUS_OK;
            } else {
                return C79CRT_STATUS_PLATFORM_FAILURE;
            }
        }
    }

    result = ReadFile(
        server->pipe,
        bytes,
        (DWORD)sizeof(bytes),
        &bytes_read,
        NULL
    );
    if (!result) {
        error = GetLastError();
        if (error == ERROR_NO_DATA || error == ERROR_PIPE_LISTENING) {
            return C79CRT_STATUS_OK;
        }
        if (error == ERROR_BROKEN_PIPE) {
            reset_connection(server);
            return C79CRT_STATUS_OK;
        }
        reset_connection(server);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    if (bytes_read == 0U) {
        return C79CRT_STATUS_OK;
    }

    status = c79crt_pipe_decode(bytes, (size_t)bytes_read, out_message);
    if (status != C79CRT_STATUS_OK) {
        reset_connection(server);
        return status;
    }
    if (!server->handshaken) {
        if (out_message->type != C79CRT_PIPE_MESSAGE_HELLO) {
            reset_connection(server);
            return C79CRT_STATUS_ABI_MISMATCH;
        }
        server->handshaken = 1;
        return send_ack(server);
    }
    if (out_message->type == C79CRT_PIPE_MESSAGE_CLOSE) {
        reset_connection(server);
        return C79CRT_STATUS_OK;
    }
    if (out_message->type == C79CRT_PIPE_MESSAGE_TEXT ||
        out_message->type == C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN ||
        out_message->type == C79CRT_PIPE_MESSAGE_SNAPSHOT_END) {
        *out_has_message = 1;
        return C79CRT_STATUS_OK;
    }
    return C79CRT_STATUS_INVALID_OPCODE;
}

int c79crt_pipe_server_connected(const C79CRTPipeServer *server)
{
    return server != NULL ? server->connected && server->handshaken : 0;
}
