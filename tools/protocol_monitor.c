#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_v3_client.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    uint32_t duration_ms = 10000U;
    C79CRTPipeV3Client *client = NULL;
    uint32_t elapsed = 0U;
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 ||
                    strcmp(argv[1], "-h") == 0)) {
        (void)puts("usage: c79crt-protocol-monitor [DURATION_MS]");
        return 0;
    }
    if (argc > 2) {
        (void)fputs(
            "usage: c79crt-protocol-monitor [DURATION_MS]\n", stderr
        );
        return 2;
    }
    if (argc == 2) {
        char *end = NULL;
        unsigned long parsed = strtoul(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || parsed == 0UL ||
            parsed > UINT32_MAX) {
            (void)fputs("invalid duration in milliseconds\n", stderr);
            return 2;
        }
        duration_ms = (uint32_t)parsed;
    }
    if (c79crt_pipe_v3_client_connect(NULL, 3000U, &client) !=
        C79CRT_STATUS_OK) {
        (void)fputs("Start c79-crt before the protocol monitor.\n", stderr);
        return 1;
    }
    (void)puts("type request_id value_a/value_b text");
    while (elapsed < duration_ms) {
        C79CRTPipeV3Message message;
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_v3_client_poll(
            client, &message, &has_message
        );
        if (status != C79CRT_STATUS_OK) {
            c79crt_pipe_v3_client_destroy(client);
            return 1;
        }
        if (has_message) {
            (void)printf(
                "%u %u %u/%u %s\n",
                (unsigned int)message.type,
                (unsigned int)message.request_id,
                (unsigned int)message.value_a,
                (unsigned int)message.value_b,
                message.text
            );
        }
        Sleep(10U);
        elapsed += 10U;
    }
    c79crt_pipe_v3_client_destroy(client);
    return 0;
}
