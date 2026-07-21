#include "c79crt/pipe_v3.h"

#include <string.h>

static void write_u16(uint8_t *target, uint16_t value)
{
    target[0] = (uint8_t)(value & 0xFFU);
    target[1] = (uint8_t)((value >> 8U) & 0xFFU);
}

static void write_u32(uint8_t *target, uint32_t value)
{
    target[0] = (uint8_t)(value & 0xFFU);
    target[1] = (uint8_t)((value >> 8U) & 0xFFU);
    target[2] = (uint8_t)((value >> 16U) & 0xFFU);
    target[3] = (uint8_t)((value >> 24U) & 0xFFU);
}

static uint16_t read_u16(const uint8_t *source)
{
    return (uint16_t)((uint16_t)source[0] |
        ((uint16_t)source[1] << 8U));
}

static uint32_t read_u32(const uint8_t *source)
{
    return (uint32_t)source[0] |
        ((uint32_t)source[1] << 8U) |
        ((uint32_t)source[2] << 16U) |
        ((uint32_t)source[3] << 24U);
}

static int type_is_valid(C79CRTPipeV3MessageType type)
{
    return type >= C79CRT_V3_HELLO && type <= C79CRT_V3_RECONNECT;
}

static C79CRTStatus validate_message(const C79CRTPipeV3Message *message)
{
    size_t length;
    if (message == NULL || !type_is_valid(message->type) ||
        message->color >= C79CRT_PALETTE_SIZE ||
        message->severity > C79CRT_SEVERITY_CRITICAL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    length = strlen(message->text);
    if (length > C79CRT_PIPE_V3_TEXT_MAX ||
        length != message->text_length) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    if ((message->type == C79CRT_V3_REQUEST ||
         message->type == C79CRT_V3_RESULT ||
         message->type == C79CRT_V3_ERROR) && message->request_id == 0U) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (message->type == C79CRT_V3_PROGRESS &&
        (message->value_b == 0U || message->value_a > message->value_b)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_v3_message_set_text(
    C79CRTPipeV3Message *message,
    const char *text
)
{
    size_t length;
    if (message == NULL || text == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    length = strlen(text);
    if (length > C79CRT_PIPE_V3_TEXT_MAX) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    memcpy(message->text, text, length + 1U);
    message->text_length = (uint16_t)length;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_v3_encode(
    const C79CRTPipeV3Message *message,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_length
)
{
    size_t total_length;
    C79CRTStatus status;
    if (output == NULL || out_length == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_length = 0U;
    status = validate_message(message);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    total_length = C79CRT_PIPE_V3_HEADER_SIZE + message->text_length;
    if (output_capacity < total_length) {
        return C79CRT_STATUS_OUT_OF_BOUNDS;
    }
    memset(output, 0, total_length);
    write_u32(output + 0U, C79CRT_PIPE_V3_MAGIC);
    write_u16(output + 4U, C79CRT_PIPE_V3_VERSION);
    write_u16(output + 6U, (uint16_t)message->type);
    write_u32(output + 8U, (uint32_t)total_length);
    write_u32(output + 12U, message->request_id);
    write_u32(output + 16U, message->flags);
    output[20U] = (uint8_t)message->color;
    output[21U] = (uint8_t)message->severity;
    write_u32(output + 24U, message->value_a);
    write_u32(output + 28U, message->value_b);
    write_u16(output + 32U, message->text_length);
    if (message->text_length != 0U) {
        memcpy(
            output + C79CRT_PIPE_V3_HEADER_SIZE,
            message->text,
            message->text_length
        );
    }
    *out_length = total_length;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_v3_decode(
    const uint8_t *data,
    size_t length,
    C79CRTPipeV3Message *out_message
)
{
    uint32_t declared_length;
    uint16_t text_length;
    if (data == NULL || out_message == NULL ||
        length < C79CRT_PIPE_V3_HEADER_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (read_u32(data) != C79CRT_PIPE_V3_MAGIC ||
        read_u16(data + 4U) != C79CRT_PIPE_V3_VERSION) {
        return C79CRT_STATUS_ABI_MISMATCH;
    }
    declared_length = read_u32(data + 8U);
    text_length = read_u16(data + 32U);
    if (declared_length != length ||
        text_length > C79CRT_PIPE_V3_TEXT_MAX ||
        C79CRT_PIPE_V3_HEADER_SIZE + (size_t)text_length != length) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    memset(out_message, 0, sizeof(*out_message));
    out_message->type = (C79CRTPipeV3MessageType)read_u16(data + 6U);
    out_message->request_id = read_u32(data + 12U);
    out_message->flags = read_u32(data + 16U);
    out_message->color = (C79CRTColor)data[20U];
    out_message->severity = (C79CRTSeverity)data[21U];
    out_message->value_a = read_u32(data + 24U);
    out_message->value_b = read_u32(data + 28U);
    out_message->text_length = text_length;
    if (text_length != 0U) {
        memcpy(
            out_message->text,
            data + C79CRT_PIPE_V3_HEADER_SIZE,
            text_length
        );
    }
    out_message->text[text_length] = '\0';
    return validate_message(out_message) == C79CRT_STATUS_OK ?
        C79CRT_STATUS_OK : C79CRT_STATUS_INVALID_OPCODE;
}

int c79crt_pipe_v3_type_is_host_to_terminal(
    C79CRTPipeV3MessageType type
)
{
    switch (type) {
        case C79CRT_V3_HELLO:
        case C79CRT_V3_HEARTBEAT:
        case C79CRT_V3_TEXT:
        case C79CRT_V3_STATUS:
        case C79CRT_V3_PROGRESS:
        case C79CRT_V3_ALERT:
        case C79CRT_V3_SNAPSHOT_BEGIN:
        case C79CRT_V3_SNAPSHOT_END:
        case C79CRT_V3_PROMPT:
        case C79CRT_V3_REQUEST:
        case C79CRT_V3_CLOSE:
        case C79CRT_V3_RECONNECT:
            return 1;
        default:
            return 0;
    }
}

int c79crt_pipe_v3_type_is_terminal_to_host(
    C79CRTPipeV3MessageType type
)
{
    switch (type) {
        case C79CRT_V3_READY:
        case C79CRT_V3_HEARTBEAT:
        case C79CRT_V3_CAPABILITIES:
        case C79CRT_V3_COMMAND_SUBMITTED:
        case C79CRT_V3_INPUT_CANCELLED:
        case C79CRT_V3_RESULT:
        case C79CRT_V3_ERROR:
        case C79CRT_V3_CLOSE:
        case C79CRT_V3_RECONNECT:
            return 1;
        default:
            return 0;
    }
}
