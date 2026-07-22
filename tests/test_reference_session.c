#include "c79crt/reference_session.h"
#include "c79crt/profile.h"

#include <stdio.h>

static int execute(
    C79CRTReferenceSession *session,
    C79CRTDisplay *display,
    const char *command,
    C79CRTReferenceState expected
)
{
    int handled = 0;
    C79CRTStatus status = c79crt_reference_session_execute(
        session, display, command, &handled
    );
    return status == C79CRT_STATUS_OK && handled &&
        session->state == expected;
}

int main(void)
{
    C79CRTDisplay *display = NULL;
    C79CRTReferenceSession session;
    C79CRTAudioCue cue;
    unsigned int guard;

    if (c79crt_display_create(c79crt_profile_clean(), &display) !=
        C79CRT_STATUS_OK) {
        return 1;
    }
    c79crt_reference_session_init(&session);
    if (!execute(&session, display, "start psu_pms_res.s",
            C79CRT_REFERENCE_EXPECT_PORT_QUERY) ||
        !execute(&session, display, "port 21",
            C79CRT_REFERENCE_EXPECT_PORT_OPEN) ||
        !execute(&session, display, "port open 21",
            C79CRT_REFERENCE_EXPECT_PING) ||
        !execute(&session, display, "ping 275.6.92.157",
            C79CRT_REFERENCE_EXPECT_ACCEPT) ||
        !execute(&session, display, "y", C79CRT_REFERENCE_COMPLETE)) {
        (void)fputs("FAIL: reference state progression\n", stderr);
        c79crt_display_destroy(display);
        return 1;
    }
    cue = C79CRT_AUDIO_NONE;
    for (guard = 0U; guard < 200U && !c79crt_display_is_idle(display);
         ++guard) {
        if (c79crt_display_update(display, 250U, guard * 250U) !=
            C79CRT_STATUS_OK) {
            c79crt_display_destroy(display);
            return 1;
        }
        {
            C79CRTAudioCue next = c79crt_display_take_audio_cue(display);
            if (next != C79CRT_AUDIO_NONE) {
                cue = next;
            }
        }
    }
    if (guard == 200U || cue == C79CRT_AUDIO_NONE) {
        (void)fputs("FAIL: reference actions or audio cues\n", stderr);
        c79crt_display_destroy(display);
        return 1;
    }
    c79crt_display_destroy(display);
    (void)puts("PASS: deterministic reference interaction state machine");
    return 0;
}
