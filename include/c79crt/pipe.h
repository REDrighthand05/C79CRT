#ifndef C79CRT_PIPE_H
#define C79CRT_PIPE_H

#include "c79crt/profile.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_PIPE_PROTOCOL_VERSION 2U
#define C79CRT_PIPE_MAGIC 0x43525439U
#define C79CRT_PIPE_TEXT_MAX 240U
#define C79CRT_PIPE_DEFAULT_NAME "\\\\.\\pipe\\c79crt-v2"

typedef enum {
    C79CRT_PIPE_MESSAGE_HELLO = 1,
    C79CRT_PIPE_MESSAGE_ACK,
    C79CRT_PIPE_MESSAGE_TEXT,
    C79CRT_PIPE_MESSAGE_CLOSE,
    C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN,
    C79CRT_PIPE_MESSAGE_SNAPSHOT_END
} C79CRTPipeMessageType;

typedef struct {
    C79CRTPipeMessageType type;
    C79CRTColor color;
    uint16_t interval_ms;
    uint16_t text_length;
    char text[C79CRT_PIPE_TEXT_MAX + 1U];
} C79CRTPipeMessage;

C79CRTStatus c79crt_pipe_encode(
    const C79CRTPipeMessage *message,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_length
);
C79CRTStatus c79crt_pipe_decode(
    const uint8_t *data,
    size_t length,
    C79CRTPipeMessage *out_message
);

#endif
