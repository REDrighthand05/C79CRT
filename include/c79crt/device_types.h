#ifndef C79CRT_DEVICE_TYPES_H
#define C79CRT_DEVICE_TYPES_H

#include "c79crt/profile.h"

#include <stdint.h>

#define C79CRT_DEVICE_API_VERSION 1U
#define C79CRT_DEVICE_TEXT_MAX 255U

typedef enum {
    C79CRT_INPUT_EVENT_NONE = 0,
    C79CRT_INPUT_EVENT_COMMAND_SUBMITTED,
    C79CRT_INPUT_EVENT_CANCELLED,
    C79CRT_INPUT_EVENT_WINDOW_CLOSED
} C79CRTInputEventType;

typedef struct {
    uint32_t struct_size;
    uint32_t type;
    uint64_t sequence;
    uint16_t text_length;
    uint16_t reserved;
    char text[C79CRT_DEVICE_TEXT_MAX + 1U];
} C79CRTInputEvent;

enum {
    C79CRT_CAP_TEXT = 1U << 0,
    C79CRT_CAP_STATUS = 1U << 1,
    C79CRT_CAP_PROGRESS = 1U << 2,
    C79CRT_CAP_ALERT = 1U << 3,
    C79CRT_CAP_PROMPT = 1U << 4,
    C79CRT_CAP_INPUT_EVENTS = 1U << 5,
    C79CRT_CAP_SNAPSHOT = 1U << 6,
    C79CRT_CAP_SEMANTIC_AUDIO = 1U << 7
};

typedef struct {
    uint32_t struct_size;
    uint32_t api_version;
    uint32_t feature_flags;
    uint32_t columns;
    uint32_t rows;
    uint32_t semantic_color_count;
    uint32_t input_event_capacity;
    char device_id[48];
    char profile_id[32];
} C79CRTCapabilities;

#endif
