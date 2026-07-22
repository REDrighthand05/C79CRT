#include "c79crt/pipe.h"

#include <string.h>

#define PIPE_HEADER_SIZE 16U
#define PIPE_TEXT_META_SIZE 4U

static void put_u16(uint8_t *output, uint16_t value)
{
    output[0] = (uint8_t)(value & 0xFFU);
    output[1] = (uint8_t)((value >> 8U) & 0xFFU);
}

static void put_u32(uint8_t *output, uint32_t value)
{
    output[0] = (uint8_t)(value & 0xFFU);
    output[1] = (uint8_t)((value >> 8U) & 0xFFU);
    output[2] = (uint8_t)((value >> 16U) & 0xFFU);
    output[3] = (uint8_t)((value >> 24U) & 0xFFU);
}

static uint16_t get_u16(const uint8_t *input)
{
    return (uint16_t)((uint16_t)input[0] |
        ((uint16_t)input[1] << 8U));
}

static uint32_t get_u32(const uint8_t *input)
{
    return (uint32_t)input[0] |
        ((uint32_t)input[1] << 8U) |
        ((uint32_t)input[2] << 16U) |
        ((uint32_t)input[3] << 24U);
}

C79CRTStatus c79crt_pipe_encode(
    const C79CRTPipeMessage *message,
    uint8_t *output,
    size_t output_capacity,
    size_t *out_length
)
{
    size_t payload_length = 0U;
    size_t total_length;

    if (message == NULL || output == NULL || out_length == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (message->type < C79CRT_PIPE_MESSAGE_HELLO ||
        message->type > C79CRT_PIPE_MESSAGE_SNAPSHOT_END) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    if (message->type == C79CRT_PIPE_MESSAGE_TEXT) {
        if (message->text_length > C79CRT_PIPE_TEXT_MAX ||
            message->text[message->text_length] != '\0' ||
            message->color >= C79CRT_PALETTE_SIZE) {
            return C79CRT_STATUS_TEXT_TOO_LONG;
        }
        payload_length = PIPE_TEXT_META_SIZE + message->text_length;
    }
    total_length = PIPE_HEADER_SIZE + payload_length;
    if (output_capacity < total_length) {
        return C79CRT_STATUS_OUT_OF_BOUNDS;
    }

    put_u32(output, C79CRT_PIPE_MAGIC);
    put_u16(output + 4U, C79CRT_PIPE_PROTOCOL_VERSION);
    put_u16(output + 6U, (uint16_t)message->type);
    put_u32(output + 8U, (uint32_t)payload_length);
    put_u32(output + 12U, 0U);
    if (message->type == C79CRT_PIPE_MESSAGE_TEXT) {
        output[16U] = (uint8_t)message->color;
        output[17U] = 0U;
        put_u16(output + 18U, message->interval_ms);
        memcpy(output + 20U, message->text, message->text_length);
    }
    *out_length = total_length;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_pipe_decode(
    const uint8_t *data,
    size_t length,
    C79CRTPipeMessage *out_message
)
{
    uint32_t payload_length;
    uint16_t type;

    if (data == NULL || out_message == NULL || length < PIPE_HEADER_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (get_u32(data) != C79CRT_PIPE_MAGIC ||
        get_u16(data + 4U) != C79CRT_PIPE_PROTOCOL_VERSION) {
        return C79CRT_STATUS_ABI_MISMATCH;
    }
    type = get_u16(data + 6U);
    payload_length = get_u32(data + 8U);
    if ((size_t)payload_length + PIPE_HEADER_SIZE != length ||
        type < (uint16_t)C79CRT_PIPE_MESSAGE_HELLO ||
        type > (uint16_t)C79CRT_PIPE_MESSAGE_SNAPSHOT_END) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }

    memset(out_message, 0, sizeof(*out_message));
    out_message->type = (C79CRTPipeMessageType)type;
    out_message->color = C79CRT_COLOR_DEFAULT_TEXT;
    if (out_message->type == C79CRT_PIPE_MESSAGE_TEXT) {
        size_t text_length;
        if (payload_length < PIPE_TEXT_META_SIZE) {
            return C79CRT_STATUS_INVALID_OPCODE;
        }
        text_length = payload_length - PIPE_TEXT_META_SIZE;
        if (text_length > C79CRT_PIPE_TEXT_MAX ||
            data[16U] >= C79CRT_PALETTE_SIZE) {
            return C79CRT_STATUS_TEXT_TOO_LONG;
        }
        out_message->color = (C79CRTColor)data[16U];
        out_message->interval_ms = get_u16(data + 18U);
        out_message->text_length = (uint16_t)text_length;
        memcpy(out_message->text, data + 20U, text_length);
        out_message->text[text_length] = '\0';
    }
    return C79CRT_STATUS_OK;
}
