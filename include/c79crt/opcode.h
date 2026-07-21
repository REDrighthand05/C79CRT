#ifndef C79CRT_OPCODE_H
#define C79CRT_OPCODE_H

#include "c79crt/profile.h"
#include "c79crt/audio.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_OPCODE_VERSION 1U
#define C79CRT_OPCODE_TEXT_MAX 240U
#define C79CRT_OPCODE_QUEUE_CAPACITY 256U

typedef enum {
    C79CRT_OP_CLEAR_SCREEN = 1,
    C79CRT_OP_SET_CURSOR,
    C79CRT_OP_SET_STYLE,
    C79CRT_OP_PUT_CHAR,
    C79CRT_OP_WRITE_TEXT,
    C79CRT_OP_NEWLINE,
    C79CRT_OP_WAIT,
    C79CRT_OP_STATUS_OK,
    C79CRT_OP_STATUS_WARN,
    C79CRT_OP_STATUS_FAIL,
    C79CRT_OP_BELL,
    C79CRT_OP_ENTER_INPUT_MODE,
    C79CRT_OP_LEAVE_INPUT_MODE,
    C79CRT_OP_FLUSH,
    C79CRT_OP_AUDIO_CUE
} C79CRTOpcodeType;

enum {
    C79CRT_OP_FLAG_CRITICAL = 1U << 0
};

typedef struct {
    uint16_t version;
    uint16_t type;
    uint32_t flags;
    uint32_t payload_length;
    uint32_t duration_ms;
    uint16_t interval_ms;
    uint16_t text_length;
    uint16_t x;
    uint16_t y;
    uint8_t foreground;
    uint8_t background;
    uint8_t attributes;
    uint8_t audio_cue_id;
    char text[C79CRT_OPCODE_TEXT_MAX + 1U];
} C79CRTOpcode;

typedef struct C79CRTOpcodeQueue C79CRTOpcodeQueue;

C79CRTStatus c79crt_opcode_queue_create(C79CRTOpcodeQueue **out_queue);
void c79crt_opcode_queue_destroy(C79CRTOpcodeQueue *queue);
void c79crt_opcode_queue_clear(C79CRTOpcodeQueue *queue);
size_t c79crt_opcode_queue_count(const C79CRTOpcodeQueue *queue);
size_t c79crt_opcode_queue_capacity(const C79CRTOpcodeQueue *queue);
C79CRTStatus c79crt_opcode_queue_push(
    C79CRTOpcodeQueue *queue,
    const C79CRTOpcode *operation
);
C79CRTStatus c79crt_opcode_queue_pop(
    C79CRTOpcodeQueue *queue,
    C79CRTOpcode *out_operation
);
C79CRTStatus c79crt_opcode_make_text(
    C79CRTOpcode *out_operation,
    C79CRTOpcodeType type,
    const char *text,
    uint16_t interval_ms
);

#endif
