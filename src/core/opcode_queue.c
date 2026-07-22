#include "c79crt/opcode.h"

#include <stdlib.h>
#include <string.h>

struct C79CRTOpcodeQueue {
    C79CRTOpcode items[C79CRT_OPCODE_QUEUE_CAPACITY];
    size_t head;
    size_t tail;
    size_t count;
};

static int opcode_type_valid(uint16_t type)
{
    return type >= (uint16_t)C79CRT_OP_CLEAR_SCREEN &&
           type <= (uint16_t)C79CRT_OP_AUDIO_CUE;
}

C79CRTStatus c79crt_opcode_queue_create(C79CRTOpcodeQueue **out_queue)
{
    C79CRTOpcodeQueue *queue;

    if (out_queue == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_queue = NULL;
    queue = (C79CRTOpcodeQueue *)calloc(1U, sizeof(*queue));
    if (queue == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    *out_queue = queue;
    return C79CRT_STATUS_OK;
}

void c79crt_opcode_queue_destroy(C79CRTOpcodeQueue *queue)
{
    free(queue);
}

void c79crt_opcode_queue_clear(C79CRTOpcodeQueue *queue)
{
    if (queue != NULL) {
        memset(queue, 0, sizeof(*queue));
    }
}

size_t c79crt_opcode_queue_count(const C79CRTOpcodeQueue *queue)
{
    return queue != NULL ? queue->count : 0U;
}

size_t c79crt_opcode_queue_capacity(const C79CRTOpcodeQueue *queue)
{
    return queue != NULL ? C79CRT_OPCODE_QUEUE_CAPACITY : 0U;
}

C79CRTStatus c79crt_opcode_queue_push(
    C79CRTOpcodeQueue *queue,
    const C79CRTOpcode *operation
)
{
    if (queue == NULL || operation == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (operation->version != C79CRT_OPCODE_VERSION ||
        !opcode_type_valid(operation->type)) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    if (operation->text_length > C79CRT_OPCODE_TEXT_MAX ||
        operation->text[operation->text_length] != '\0') {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    if (queue->count == C79CRT_OPCODE_QUEUE_CAPACITY) {
        return C79CRT_STATUS_QUEUE_FULL;
    }

    queue->items[queue->tail] = *operation;
    queue->tail = (queue->tail + 1U) % C79CRT_OPCODE_QUEUE_CAPACITY;
    ++queue->count;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_opcode_queue_pop(
    C79CRTOpcodeQueue *queue,
    C79CRTOpcode *out_operation
)
{
    if (queue == NULL || out_operation == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (queue->count == 0U) {
        return C79CRT_STATUS_QUEUE_EMPTY;
    }

    *out_operation = queue->items[queue->head];
    queue->head = (queue->head + 1U) % C79CRT_OPCODE_QUEUE_CAPACITY;
    --queue->count;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_opcode_make_text(
    C79CRTOpcode *out_operation,
    C79CRTOpcodeType type,
    const char *text,
    uint16_t interval_ms
)
{
    size_t length;

    if (out_operation == NULL || text == NULL ||
        (type != C79CRT_OP_WRITE_TEXT && type != C79CRT_OP_PUT_CHAR)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    length = strlen(text);
    if (length > C79CRT_OPCODE_TEXT_MAX) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }

    memset(out_operation, 0, sizeof(*out_operation));
    out_operation->version = C79CRT_OPCODE_VERSION;
    out_operation->type = (uint16_t)type;
    out_operation->payload_length = (uint32_t)length;
    out_operation->interval_ms = interval_ms;
    out_operation->text_length = (uint16_t)length;
    memcpy(out_operation->text, text, length + 1U);
    return C79CRT_STATUS_OK;
}
