#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe.h"
#include "c79crt/status.h"

#include <stdio.h>
#include <string.h>

static C79CRTStatus send_message(
    HANDLE pipe,
    const C79CRTPipeMessage *message
)
{
    uint8_t bytes[512];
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

int main(int argc, char **argv)
{
    const char *text = argc > 1 ?
        argv[1] : "PIPE EVENT: EXTERNAL HOST CONNECTED [ OK ]";
    HANDLE pipe;
    DWORD mode = PIPE_READMODE_MESSAGE;
    uint8_t reply[512];
    DWORD reply_length;
    C79CRTPipeMessage message;
    C79CRTPipeMessage decoded;
    C79CRTStatus status;

    if (!WaitNamedPipeA(C79CRT_PIPE_DEFAULT_NAME, 3000U)) {
        (void)fprintf(stderr, "terminal pipe is not available\n");
        return 1;
    }
    pipe = CreateFileA(
        C79CRT_PIPE_DEFAULT_NAME,
        GENERIC_READ | GENERIC_WRITE,
        0U,
        NULL,
        OPEN_EXISTING,
        0U,
        NULL
    );
    if (pipe == INVALID_HANDLE_VALUE ||
        !SetNamedPipeHandleState(pipe, &mode, NULL, NULL)) {
        (void)fprintf(stderr, "could not connect to terminal pipe\n");
        if (pipe != INVALID_HANDLE_VALUE) {
            CloseHandle(pipe);
        }
        return 1;
    }

    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_HELLO;
    status = send_message(pipe, &message);
    if (status == C79CRT_STATUS_OK) {
        if (!ReadFile(
                pipe, reply, sizeof(reply), &reply_length, NULL
            )) {
            status = C79CRT_STATUS_PLATFORM_FAILURE;
        } else {
            status = c79crt_pipe_decode(reply, reply_length, &decoded);
            if (status == C79CRT_STATUS_OK &&
                decoded.type != C79CRT_PIPE_MESSAGE_ACK) {
                status = C79CRT_STATUS_ABI_MISMATCH;
            }
        }
    }
    if (status == C79CRT_STATUS_OK) {
        size_t length = strlen(text);
        if (length > C79CRT_PIPE_TEXT_MAX) {
            length = C79CRT_PIPE_TEXT_MAX;
        }
        memset(&message, 0, sizeof(message));
        message.type = C79CRT_PIPE_MESSAGE_TEXT;
        message.color = C79CRT_COLOR_SUCCESS;
        message.interval_ms = 14U;
        message.text_length = (uint16_t)length;
        memcpy(message.text, text, length);
        message.text[length] = '\0';
        status = send_message(pipe, &message);
    }
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_CLOSE;
    if (status == C79CRT_STATUS_OK) {
        status = send_message(pipe, &message);
    }
    CloseHandle(pipe);

    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(
            stderr, "pipe send failed: %s\n", c79crt_status_string(status)
        );
        return 1;
    }
    (void)puts("message sent to C79 CRT named pipe");
    return 0;
}
