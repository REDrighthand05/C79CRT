#include "c79crt/pipe_client.h"
#include "c79crt/status.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    const char *text = argc > 1 ?
        argv[1] : "PIPE EVENT: EXTERNAL HOST CONNECTED [ OK ]";
    C79CRTPipeClient *client = NULL;
    C79CRTPipeMessage message;
    C79CRTStatus status = c79crt_pipe_client_connect(
        NULL, 3000U, &client
    );

    if (status == C79CRT_STATUS_OK) {
        size_t length = strlen(text);
        if (length > C79CRT_PIPE_TEXT_MAX) {
            length = C79CRT_PIPE_TEXT_MAX;
        }
        memset(&message, 0, sizeof(message));
        message.type = C79CRT_PIPE_MESSAGE_TEXT;
        message.color = C79CRT_COLOR_SUCCESS;
        message.interval_ms = 14U;
        message.text_length = (uint16_t)length;
        memcpy(message.text, text, length);
        message.text[length] = '\0';
        status = c79crt_pipe_client_send(client, &message);
    }
    c79crt_pipe_client_destroy(client);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(
            stderr, "pipe send failed: %s\n", c79crt_status_string(status)
        );
        return 1;
    }
    (void)puts("message sent to C79 CRT named pipe");
    return 0;
}
