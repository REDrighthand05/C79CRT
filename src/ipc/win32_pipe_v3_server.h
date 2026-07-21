#ifndef C79CRT_WIN32_PIPE_V3_SERVER_H
#define C79CRT_WIN32_PIPE_V3_SERVER_H

#include "c79crt/pipe_v3.h"
#include "c79crt/status.h"

typedef struct C79CRTPipeV3Server C79CRTPipeV3Server;

C79CRTStatus c79crt_pipe_v3_server_create(
    const char *pipe_name,
    C79CRTPipeV3Server **out_server
);
void c79crt_pipe_v3_server_destroy(C79CRTPipeV3Server *server);
C79CRTStatus c79crt_pipe_v3_server_poll(
    C79CRTPipeV3Server *server,
    C79CRTPipeV3Message *out_message,
    int *out_has_message
);
C79CRTStatus c79crt_pipe_v3_server_send(
    C79CRTPipeV3Server *server,
    const C79CRTPipeV3Message *message
);
int c79crt_pipe_v3_server_connected(const C79CRTPipeV3Server *server);

#endif
