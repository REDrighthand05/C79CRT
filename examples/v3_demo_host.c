#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_v3_client.h"

#include <stdio.h>
#include <string.h>

static C79CRTStatus send_message(
    C79CRTPipeV3Client *client,
    C79CRTPipeV3MessageType type,
    const char *text,
    C79CRTSeverity severity,
    uint32_t value_a,
    uint32_t value_b
)
{
    C79CRTPipeV3Message message;
    C79CRTStatus status;
    memset(&message, 0, sizeof(message));
    message.type = type;
    message.color = severity == C79CRT_SEVERITY_OK ?
        C79CRT_COLOR_DEFAULT_TEXT :
        severity == C79CRT_SEVERITY_WARNING ? C79CRT_COLOR_WARNING :
        severity == C79CRT_SEVERITY_ERROR ? C79CRT_COLOR_ERROR :
        C79CRT_COLOR_CRITICAL;
    message.severity = severity;
    message.value_a = value_a;
    message.value_b = value_b;
    status = c79crt_pipe_v3_message_set_text(
        &message, text != NULL ? text : ""
    );
    return status == C79CRT_STATUS_OK ?
        c79crt_pipe_v3_client_send(client, &message) : status;
}

int main(void)
{
    C79CRTPipeV3Client *client = NULL;
    C79CRTStatus status;
    unsigned int attempt;

    status = c79crt_pipe_v3_client_connect(NULL, 5000U, &client);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(
            stderr, "Open c79-crt first; v3 connect failed: %d\n", status
        );
        return 1;
    }
    status = send_message(
        client, C79CRT_V3_SNAPSHOT_BEGIN, "", C79CRT_SEVERITY_OK, 0U, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_TEXT,
            "GENERIC V3 HOST SNAPSHOT",
            C79CRT_SEVERITY_OK, 0U, 0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_STATUS,
            "TRANSPORT LINK", C79CRT_SEVERITY_OK, 0U, 0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_PROGRESS,
            "DEMO WORK", C79CRT_SEVERITY_OK, 62U, 100U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_ALERT,
            "SIMULATED RECOVERABLE WARNING",
            C79CRT_SEVERITY_WARNING, 0U, 0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_SNAPSHOT_END, "",
            C79CRT_SEVERITY_OK, 0U, 0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = send_message(
            client, C79CRT_V3_PROMPT, "HOST> ",
            C79CRT_SEVERITY_OK, 0U, 0U
        );
    }
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "send failed: %d\n", status);
        c79crt_pipe_v3_client_destroy(client);
        return 1;
    }

    (void)puts("Type a command in the CRT window; waiting for 30 seconds.");
    for (attempt = 0U; attempt < 3000U; ++attempt) {
        C79CRTPipeV3Message incoming;
        int has_message = 0;
        status = c79crt_pipe_v3_client_poll(
            client, &incoming, &has_message
        );
        if (status != C79CRT_STATUS_OK) {
            break;
        }
        if (has_message &&
            incoming.type == C79CRT_V3_COMMAND_SUBMITTED) {
            (void)printf("COMMAND #%u: %s\n",
                incoming.request_id, incoming.text);
            status = send_message(
                client,
                C79CRT_V3_TEXT,
                "HOST RECEIVED COMMAND; NO BUSINESS ACTION EXECUTED.",
                C79CRT_SEVERITY_OK,
                0U,
                0U
            );
            if (status == C79CRT_STATUS_OK) {
                status = send_message(
                    client, C79CRT_V3_PROMPT, "HOST> ",
                    C79CRT_SEVERITY_OK, 0U, 0U
                );
            }
            break;
        }
        Sleep(10U);
    }
    c79crt_pipe_v3_client_destroy(client);
    return status == C79CRT_STATUS_OK ? 0 : 1;
}
