#include "c79crt/opcode.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    C79CRTOpcodeQueue *queue = NULL;
    C79CRTOpcode submitted;
    C79CRTOpcode received;
    char source[] = "OWNED COPY";
    if (c79crt_opcode_queue_create(&queue) != C79CRT_STATUS_OK ||
        c79crt_opcode_make_text(
            &submitted, C79CRT_OP_WRITE_TEXT, source, 12U
        ) != C79CRT_STATUS_OK ||
        c79crt_opcode_queue_push(queue, &submitted) != C79CRT_STATUS_OK) {
        c79crt_opcode_queue_destroy(queue);
        return 1;
    }
    (void)strcpy(source, "MUTATED");
    memset(&submitted, 0, sizeof(submitted));
    if (c79crt_opcode_queue_pop(queue, &received) != C79CRT_STATUS_OK ||
        strcmp(received.text, "OWNED COPY") != 0) {
        c79crt_opcode_queue_destroy(queue);
        return 1;
    }
    (void)printf("queue owns: %s\n", received.text);
    c79crt_opcode_queue_destroy(queue);
    return 0;
}
