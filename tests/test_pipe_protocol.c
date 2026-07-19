#include "c79crt/pipe.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    C79CRTPipeMessage message;
    C79CRTPipeMessage decoded;
    uint8_t bytes[512];
    size_t length;
    C79CRTStatus status;

    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_TEXT;
    message.color = C79CRT_COLOR_SUCCESS;
    message.interval_ms = 17U;
    message.text_length = 11U;
    (void)strcpy(message.text, "hello world");

    status = c79crt_pipe_encode(
        &message, bytes, sizeof(bytes), &length
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_pipe_decode(bytes, length, &decoded);
    }
    if (status != C79CRT_STATUS_OK ||
        decoded.type != C79CRT_PIPE_MESSAGE_TEXT ||
        decoded.color != C79CRT_COLOR_SUCCESS ||
        decoded.interval_ms != 17U ||
        strcmp(decoded.text, "hello world") != 0) {
        (void)fprintf(stderr, "FAIL: pipe protocol round trip\n");
        return 1;
    }
    bytes[0] ^= 0xFFU;
    if (c79crt_pipe_decode(bytes, length, &decoded) !=
        C79CRT_STATUS_ABI_MISMATCH) {
        (void)fprintf(stderr, "FAIL: reject invalid protocol magic\n");
        return 1;
    }
    memset(&message, 0, sizeof(message));
    message.type = C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN;
    status = c79crt_pipe_encode(
        &message, bytes, sizeof(bytes), &length
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_pipe_decode(bytes, length, &decoded);
    }
    if (status != C79CRT_STATUS_OK ||
        decoded.type != C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN) {
        (void)fprintf(stderr, "FAIL: snapshot control round trip\n");
        return 1;
    }
    (void)puts("PASS: serializable named-pipe protocol");
    return 0;
}
