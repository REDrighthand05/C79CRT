#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <sddl.h>

#include "win32_pipe_v3_server.h"

#include <stdlib.h>
#include <string.h>

#define V3_BUFFER_SIZE 1024U

struct C79CRTPipeV3Server {
    HANDLE pipe;
    int connected;
    int handshaken;
};

static void reset_connection(C79CRTPipeV3Server *server)
{
    if (server != NULL && server->pipe != INVALID_HANDLE_VALUE) {
        (void)DisconnectNamedPipe(server->pipe);
        server->connected = 0;
        server->handshaken = 0;
    }
}

static C79CRTStatus write_message(
    C79CRTPipeV3Server *server,
    const C79CRTPipeV3Message *message
)
{
    uint8_t bytes[V3_BUFFER_SIZE];
    size_t length;
    DWORD written;
    C79CRTStatus status;
    if (server == NULL || message == NULL || !server->connected) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    status = c79crt_pipe_v3_encode(
        message, bytes, sizeof(bytes), &length
    );
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (!WriteFile(
            server->pipe, bytes, (DWORD)length, &written, NULL
        ) || written != (DWORD)length) {
        DWORD error = GetLastError();
        if (error == ERROR_NO_DATA || error == ERROR_BROKEN_PIPE) {
            reset_connection(server);
        }
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    return C79CRT_STATUS_OK;
}

static C79CRTStatus send_handshake(C79CRTPipeV3Server *server)
{
    C79CRTPipeV3Message message;
    C79CRTStatus status;
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_V3_READY;
    message.color = C79CRT_COLOR_DEFAULT_TEXT;
    message.severity = C79CRT_SEVERITY_OK;
    status = c79crt_pipe_v3_message_set_text(
        &message, "com.redrighthand05.c79crt"
    );
    if (status == C79CRT_STATUS_OK) {
        status = write_message(server, &message);
    }
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_V3_CAPABILITIES;
    message.color = C79CRT_COLOR_DEFAULT_TEXT;
    message.severity = C79CRT_SEVERITY_OK;
    message.flags = 0xFFU;
    message.value_a = 80U;
    message.value_b = 25U;
    status = c79crt_pipe_v3_message_set_text(
        &message,
        "text,status,progress,alert,prompt,input,snapshot,audio"
    );
    return status == C79CRT_STATUS_OK ?
        write_message(server, &message) : status;
}

C79CRTStatus c79crt_pipe_v3_server_create(
    const char *pipe_name,
    C79CRTPipeV3Server **out_server
)
{
    C79CRTPipeV3Server *server;
    const char *name = pipe_name != NULL ?
        pipe_name : C79CRT_PIPE_V3_DEFAULT_NAME;
    SECURITY_ATTRIBUTES attributes;
    PSECURITY_DESCRIPTOR descriptor = NULL;

    if (out_server == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_server = NULL;
    server = (C79CRTPipeV3Server *)calloc(1U, sizeof(*server));
    if (server == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(
            "D:P(A;;GA;;;SY)(A;;GA;;;OW)",
            SDDL_REVISION_1,
            &descriptor,
            NULL
        )) {
        free(server);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    attributes.nLength = sizeof(attributes);
    attributes.lpSecurityDescriptor = descriptor;
    attributes.bInheritHandle = FALSE;
    server->pipe = CreateNamedPipeA(
        name,
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_NOWAIT |
            PIPE_REJECT_REMOTE_CLIENTS,
        1U,
        V3_BUFFER_SIZE,
        V3_BUFFER_SIZE,
        0U,
        &attributes
    );
    LocalFree(descriptor);
    if (server->pipe == INVALID_HANDLE_VALUE) {
        free(server);
        return C79CRT_STATUS_PLATFORM_FAILURE;
    }
    *out_server = server;
    return C79CRT_STATUS_OK;
}

void c79crt_pipe_v3_server_destroy(C79CRTPipeV3Server *server)
{
    if (server != NULL) {
        if (server->pipe != INVALID_HANDLE_VALUE) {
            reset_connection(server);
            CloseHandle(server->pipe);
        }
        free(server);
    }
}

C79CRTStatus c79crt_pipe_v3_server_poll(
    C79CRTPipeV3Server *server,
    C79CRTPipeV3Message *out_message,
    int *out_has_message
)
{
    uint8_t bytes[V3_BUFFER_SIZE];
    DWORD bytes_read = 0U;
    BOOL result;
    DWORD error;
    C79CRTStatus status;

    if (server == NULL || out_message == NULL || out_has_message == NULL) {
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
            } else if (error == ERROR_PIPE_LISTENING) {
                return C79CRT_STATUS_OK;
            } else if (error == ERROR_NO_DATA) {
                reset_connection(server);
                return C79CRT_STATUS_OK;
            } else {
                return C79CRT_STATUS_PLATFORM_FAILURE;
            }
        }
    }
    result = ReadFile(
        server->pipe, bytes, (DWORD)sizeof(bytes), &bytes_read, NULL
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
    status = c79crt_pipe_v3_decode(
        bytes, (size_t)bytes_read, out_message
    );
    if (status != C79CRT_STATUS_OK) {
        reset_connection(server);
        return status;
    }
    if (!server->handshaken) {
        if (out_message->type != C79CRT_V3_HELLO) {
            reset_connection(server);
            return C79CRT_STATUS_ABI_MISMATCH;
        }
        server->handshaken = 1;
        return send_handshake(server);
    }
    if (!c79crt_pipe_v3_type_is_host_to_terminal(out_message->type)) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    *out_has_message = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_v3_server_send(
    C79CRTPipeV3Server *server,
    const C79CRTPipeV3Message *message
)
{
    if (server == NULL || message == NULL || !server->handshaken ||
        !c79crt_pipe_v3_type_is_terminal_to_host(message->type)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return write_message(server, message);
}

int c79crt_pipe_v3_server_connected(const C79CRTPipeV3Server *server)
{
    return server != NULL ? server->connected && server->handshaken : 0;
}
