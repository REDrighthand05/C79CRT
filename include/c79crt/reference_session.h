#ifndef C79CRT_REFERENCE_SESSION_H
#define C79CRT_REFERENCE_SESSION_H

#include "c79crt/display.h"
#include "c79crt/status.h"

typedef enum {
    C79CRT_REFERENCE_EXPECT_START = 0,
    C79CRT_REFERENCE_EXPECT_PORT_QUERY,
    C79CRT_REFERENCE_EXPECT_PORT_OPEN,
    C79CRT_REFERENCE_EXPECT_PING,
    C79CRT_REFERENCE_EXPECT_ACCEPT,
    C79CRT_REFERENCE_COMPLETE
} C79CRTReferenceState;

typedef struct {
    C79CRTReferenceState state;
} C79CRTReferenceSession;

void c79crt_reference_session_init(C79CRTReferenceSession *session);
C79CRTStatus c79crt_reference_session_execute(
    C79CRTReferenceSession *session,
    C79CRTDisplay *display,
    const char *command,
    int *out_handled
);

#endif
