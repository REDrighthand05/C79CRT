#ifndef C79CRT_INPUT_H
#define C79CRT_INPUT_H

#include "c79crt/screen.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

#define C79CRT_INPUT_CAPACITY 256U

typedef struct {
    char buffer[C79CRT_INPUT_CAPACITY];
    size_t length;
    size_t origin_x;
    size_t origin_y;
    int active;
} C79CRTInputLine;

void c79crt_input_line_init(C79CRTInputLine *editor);
C79CRTStatus c79crt_input_line_begin(
    C79CRTInputLine *editor,
    C79CRTScreen *screen
);
C79CRTStatus c79crt_input_line_handle(
    C79CRTInputLine *editor,
    C79CRTScreen *screen,
    uint8_t character,
    uint64_t now_ms,
    char *out_command,
    size_t out_capacity,
    int *out_submitted
);
C79CRTStatus c79crt_input_line_cancel(
    C79CRTInputLine *editor,
    C79CRTScreen *screen,
    uint64_t now_ms
);

#endif
