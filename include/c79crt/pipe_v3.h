#ifndef C79CRT_PIPE_V3_H
#define C79CRT_PIPE_V3_H

#include "c79crt/display.h"
#include "c79crt/profile.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_PIPE_V3_VERSION 3U
#define C79CRT_PIPE_V3_MAGIC 0x33545243U
#define C79CRT_PIPE_V3_HEADER_SIZE 36U
#define C79CRT_PIPE_V3_TEXT_MAX 512U
#define C79CRT_PIPE_V3_DEFAULT_NAME "\\\\.\\pipe\\c79crt-v3"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    C79CRT_V3_HELLO = 1,
    C79CRT_V3_READY,
    C79CRT_V3_HEARTBEAT,
    C79CRT_V3_CAPABILITIES,
    C79CRT_V3_TEXT,
    C79CRT_V3_STATUS,
    C79CRT_V3_PROGRESS,
    C79CRT_V3_ALERT,
    C79CRT_V3_SNAPSHOT_BEGIN,
    C79CRT_V3_SNAPSHOT_END,
    C79CRT_V3_PROMPT,
    C79CRT_V3_COMMAND_SUBMITTED,
    C79CRT_V3_INPUT_CANCELLED,
    C79CRT_V3_REQUEST,
    C79CRT_V3_RESULT,
    C79CRT_V3_ERROR,
    C79CRT_V3_CLOSE,
    C79CRT_V3_RECONNECT
} C79CRTPipeV3MessageType;

enum {
    C79CRT_V3_FLAG_RESPONSE_REQUIRED = 1U << 0,
    C79CRT_V3_FLAG_SNAPSHOT = 1U << 1,
    C79CRT_V3_FLAG_FINAL = 1U << 2
};

typedef struct {
    C79CRTPipeV3MessageType type;
    uint32_t request_id;
    uint32_t flags;
    C79CRTColor color;
    C79CRTSeverity severity;
    uint32_t value_a;
    uint32_t value_b;
    uint16_t text_length;
    char text[C79CRT_PIPE_V3_TEXT_MAX + 1U];
} C79CRTPipeV3Message;

C79CRTStatus c79crt_pipe_v3_message_set_text(
    C79CRTPipeV3Message *message,
    const char *text
);
C79CRTStatus c79crt_pipe_v3_encode(
    const C79CRTPipeV3Message *message,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_length
);
C79CRTStatus c79crt_pipe_v3_decode(
    const uint8_t *data,
    size_t length,
    C79CRTPipeV3Message *out_message
);
int c79crt_pipe_v3_type_is_host_to_terminal(
    C79CRTPipeV3MessageType type
);
int c79crt_pipe_v3_type_is_terminal_to_host(
    C79CRTPipeV3MessageType type
);

#ifdef __cplusplus
}
#endif

#endif
