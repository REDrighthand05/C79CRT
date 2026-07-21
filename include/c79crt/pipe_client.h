#ifndef C79CRT_PIPE_CLIENT_H
#define C79CRT_PIPE_CLIENT_H

#include "c79crt/pipe.h"
#include "c79crt/status.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct C79CRTPipeClient C79CRTPipeClient;

C79CRTStatus c79crt_pipe_client_connect(
    const char *pipe_name,
    uint32_t timeout_ms,
    C79CRTPipeClient **out_client
);
void c79crt_pipe_client_destroy(C79CRTPipeClient *client);
C79CRTStatus c79crt_pipe_client_send(
    C79CRTPipeClient *client,
    const C79CRTPipeMessage *message
);
int c79crt_pipe_client_is_alive(const C79CRTPipeClient *client);

#ifdef __cplusplus
}
#endif

#endif
