#include "c79crt/status.h"

const char *c79crt_status_string(C79CRTStatus status)
{
    switch (status) {
        case C79CRT_STATUS_OK: return "OK";
        case C79CRT_STATUS_INVALID_ARGUMENT: return "invalid argument";
        case C79CRT_STATUS_INVALID_DIMENSIONS: return "invalid dimensions";
        case C79CRT_STATUS_OUT_OF_MEMORY: return "out of memory";
        case C79CRT_STATUS_OUT_OF_BOUNDS: return "out of bounds";
        case C79CRT_STATUS_QUEUE_FULL: return "queue full";
        case C79CRT_STATUS_QUEUE_EMPTY: return "queue empty";
        case C79CRT_STATUS_TEXT_TOO_LONG: return "text too long";
        case C79CRT_STATUS_UNSUPPORTED_CHARACTER: return "unsupported character";
        case C79CRT_STATUS_INVALID_OPCODE: return "invalid opcode";
        case C79CRT_STATUS_PLATFORM_FAILURE: return "platform failure";
        case C79CRT_STATUS_RENDER_FAILURE: return "render failure";
        case C79CRT_STATUS_PROFILE_FAILURE: return "profile failure";
        case C79CRT_STATUS_PLUGIN_FAILURE: return "plugin failure";
        case C79CRT_STATUS_ABI_MISMATCH: return "ABI mismatch";
        case C79CRT_STATUS_INTERNAL_INVARIANT: return "internal invariant";
        default: return "unknown status";
    }
}
