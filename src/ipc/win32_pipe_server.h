#ifndef C79CRT_WIN32_PIPE_SERVER_H
#define C79CRT_WIN32_PIPE_SERVER_H

#include "c79crt/pipe.h"
#include "c79crt/status.h"

typedef struct C79CRTPipeServer C79CRTPipeServer;

C79CRTStatus c79crt_pipe_server_create(
    const char *pipe_name,
    C79CRTPipeServer **out_server
);
void c79crt_pipe_server_destroy(C79CRTPipeServer *server);
C79CRTStatus c79crt_pipe_server_poll(
    C79CRTPipeServer *server,
    C79CRTPipeMessage *out_message,
    int *out_has_message
);
int c79crt_pipe_server_connected(const C79CRTPipeServer *server);

#endif
