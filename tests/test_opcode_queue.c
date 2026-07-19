#include "c79crt/opcode.h"

#include <stdio.h>
#include <string.h>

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
    C79CRTOpcodeQueue *queue = NULL;
    C79CRTOpcode operation;
    C79CRTOpcode observed;
    size_t index;
    int passed = 1;

    passed &= check(
        c79crt_opcode_queue_create(&queue) == C79CRT_STATUS_OK,
        "create queue"
    );
    passed &= check(
        c79crt_opcode_make_text(
            &operation, C79CRT_OP_WRITE_TEXT, "copied text", 25U
        ) == C79CRT_STATUS_OK,
        "make text operation"
    );
    passed &= check(
        c79crt_opcode_queue_push(queue, &operation) == C79CRT_STATUS_OK,
        "push operation"
    );
    (void)strcpy(operation.text, "changed");
    passed &= check(
        c79crt_opcode_queue_pop(queue, &observed) == C79CRT_STATUS_OK &&
        strcmp(observed.text, "copied text") == 0,
        "queue owns copied text"
    );

    operation.type = (uint16_t)C79CRT_OP_CLEAR_SCREEN;
    operation.text_length = 0U;
    operation.text[0] = '\0';
    for (index = 0U; index < C79CRT_OPCODE_QUEUE_CAPACITY; ++index) {
        passed &= check(
            c79crt_opcode_queue_push(queue, &operation) == C79CRT_STATUS_OK,
            "fill queue"
        );
    }
    passed &= check(
        c79crt_opcode_queue_push(queue, &operation) ==
            C79CRT_STATUS_QUEUE_FULL,
        "full queue rejects operation"
    );

    c79crt_opcode_queue_destroy(queue);
    if (!passed) {
        return 1;
    }
    (void)puts("PASS: opcode queue");
    return 0;
}
