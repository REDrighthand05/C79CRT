#include "c79crt/pipe_v3.h"

#include <stdio.h>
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

static int check(int condition, const char *message)
{
    if (!condition) {
        (void)fprintf(stderr, "FAIL: %s\n", message);
        return 0;
    }
    return 1;
}

int main(void)
{
    C79CRTPipeV3Message source;
    C79CRTPipeV3Message decoded;
    uint8_t bytes[1024];
    char oversized[C79CRT_PIPE_V3_TEXT_MAX + 2U];
    size_t length = 0U;
    int passed = 1;

    memset(&source, 0, sizeof(source));
    source.type = C79CRT_V3_PROGRESS;
    source.color = C79CRT_COLOR_DEFAULT_TEXT;
    source.severity = C79CRT_SEVERITY_OK;
    source.request_id = 42U;
    source.value_a = 7U;
    source.value_b = 10U;
    passed &= check(
        c79crt_pipe_v3_message_set_text(&source, "fixture") ==
            C79CRT_STATUS_OK,
        "set text"
    );
    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "encode progress"
    );
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_OK,
        "decode progress"
    );
    passed &= check(
        decoded.type == C79CRT_V3_PROGRESS &&
        decoded.request_id == 42U && decoded.value_a == 7U &&
        decoded.value_b == 10U && strcmp(decoded.text, "fixture") == 0,
        "round trip preserves fields"
    );
    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, C79CRT_PIPE_V3_HEADER_SIZE - 1U, &length
        ) == C79CRT_STATUS_OUT_OF_BOUNDS,
        "reject undersized encode buffer"
    );

    source.type = C79CRT_V3_TEXT;
    source.request_id = 0U;
    source.value_a = 0U;
    source.value_b = 0U;
    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "encode untrusted text"
    );
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_OK && decoded.type == C79CRT_V3_TEXT &&
        !c79crt_pipe_v3_type_is_terminal_to_host(decoded.type),
        "TEXT remains TEXT and never becomes COMMAND"
    );

    passed &= check(
        c79crt_pipe_v3_decode(
            bytes, C79CRT_PIPE_V3_HEADER_SIZE - 1U, &decoded
        ) == C79CRT_STATUS_INVALID_ARGUMENT,
        "reject truncated header"
    );

    bytes[0] ^= 0xFFU;
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_ABI_MISMATCH,
        "reject bad magic"
    );
    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after bad magic"
    );
    write_u16(bytes + 4U, C79CRT_PIPE_V3_VERSION + 1U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_ABI_MISMATCH,
        "reject unsupported version"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after bad version"
    );
    write_u32(bytes + 8U, (uint32_t)length + 1U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject mismatched declared length"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after bad length"
    );
    write_u16(bytes + 32U, C79CRT_PIPE_V3_TEXT_MAX + 1U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject oversized declared text"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after oversized text"
    );
    write_u16(bytes + 6U, 0U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject unknown message type"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after unknown type"
    );
    bytes[20U] = (uint8_t)C79CRT_PALETTE_SIZE;
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject invalid semantic color"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after invalid color"
    );
    bytes[21U] = (uint8_t)(C79CRT_SEVERITY_CRITICAL + 1U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject invalid severity"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after invalid severity"
    );
    write_u16(bytes + 6U, (uint16_t)C79CRT_V3_REQUEST);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject request without request id"
    );

    passed &= check(
        c79crt_pipe_v3_encode(
            &source, bytes, sizeof(bytes), &length
        ) == C79CRT_STATUS_OK,
        "restore valid frame after invalid request"
    );
    write_u16(bytes + 6U, (uint16_t)C79CRT_V3_PROGRESS);
    write_u32(bytes + 24U, 2U);
    write_u32(bytes + 28U, 1U);
    passed &= check(
        c79crt_pipe_v3_decode(bytes, length, &decoded) ==
            C79CRT_STATUS_INVALID_OPCODE,
        "reject impossible progress"
    );

    memset(oversized, 'X', sizeof(oversized));
    oversized[sizeof(oversized) - 1U] = '\0';
    passed &= check(
        c79crt_pipe_v3_message_set_text(&source, oversized) ==
            C79CRT_STATUS_TEXT_TOO_LONG,
        "reject oversized source text"
    );
    passed &= check(
        c79crt_pipe_v3_type_is_host_to_terminal(C79CRT_V3_PROMPT) &&
        c79crt_pipe_v3_type_is_terminal_to_host(
            C79CRT_V3_COMMAND_SUBMITTED
        ),
        "direction contract"
    );
    if (!passed) {
        return 1;
    }
    (void)puts(
        "PASS: Pipe v3 codec, malformed frames, direction, and TEXT isolation"
    );
    return 0;
}
