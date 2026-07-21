#include "c79crt/runtime.h"

#include <stdio.h>
#include <string.h>

static C79CRTStatus push_wait(C79CRTOpcodeQueue *queue, uint32_t duration_ms)
{
    C79CRTOpcode operation;
    memset(&operation, 0, sizeof(operation));
    operation.version = C79CRT_OPCODE_VERSION;
    operation.type = C79CRT_OP_WAIT;
    operation.duration_ms = duration_ms;
    return c79crt_opcode_queue_push(queue, &operation);
}

int main(void)
{
    C79CRTScreen *screen = NULL;
    C79CRTOpcodeQueue *queue = NULL;
    C79CRTRuntime *runtime = NULL;
    C79CRTOpcode operation;
    C79CRTCell cell;
    unsigned int tick;
    if (c79crt_screen_create(20U, 4U, &screen) != C79CRT_STATUS_OK ||
        c79crt_opcode_queue_create(&queue) != C79CRT_STATUS_OK ||
        c79crt_runtime_create(screen, queue, &runtime) != C79CRT_STATUS_OK) {
        return 1;
    }
    (void)c79crt_opcode_make_text(
        &operation, C79CRT_OP_WRITE_TEXT, "ABC", 10U
    );
    (void)c79crt_opcode_queue_push(queue, &operation);
    (void)push_wait(queue, 50U);
    (void)c79crt_opcode_make_text(
        &operation, C79CRT_OP_WRITE_TEXT, "D", 0U
    );
    (void)c79crt_opcode_queue_push(queue, &operation);
    for (tick = 0U; tick < 10U; ++tick) {
        (void)c79crt_runtime_update(runtime, 10U, tick * 10U);
        (void)c79crt_screen_read_at(screen, 3U, 0U, &cell);
        (void)printf(
            "t=%3u state=%d fourth='%c'\n",
            tick * 10U,
            (int)c79crt_runtime_state(runtime),
            cell.character
        );
    }
    c79crt_runtime_destroy(runtime);
    c79crt_opcode_queue_destroy(queue);
    c79crt_screen_destroy(screen);
    return 0;
}
