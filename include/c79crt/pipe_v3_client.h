#ifndef C79CRT_PIPE_V3_CLIENT_H
#define C79CRT_PIPE_V3_CLIENT_H

#include "c79crt/pipe_v3.h"
#include "c79crt/status.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct C79CRTPipeV3Client C79CRTPipeV3Client;

C79CRTStatus c79crt_pipe_v3_client_connect(
    const char *pipe_name,
    uint32_t timeout_ms,
    C79CRTPipeV3Client **out_client
);
/* Disconnects and releases the client. It never sends C79CRT_V3_CLOSE. */
void c79crt_pipe_v3_client_destroy(C79CRTPipeV3Client *client);
C79CRTStatus c79crt_pipe_v3_client_send(
    C79CRTPipeV3Client *client,
    const C79CRTPipeV3Message *message
);
C79CRTStatus c79crt_pipe_v3_client_poll(
    C79CRTPipeV3Client *client,
    C79CRTPipeV3Message *out_message,
    int *out_has_message
);
int c79crt_pipe_v3_client_is_alive(const C79CRTPipeV3Client *client);

#ifdef __cplusplus
}
#endif

#endif
