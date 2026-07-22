#include "c79crt/reference_session.h"

#include <ctype.h>
#include <stddef.h>
#include <string.h>

typedef enum {
    REF_ACTION_TEXT = 0,
    REF_ACTION_WAIT,
    REF_ACTION_CUE
} ReferenceActionType;

typedef struct {
    ReferenceActionType type;
    C79CRTColor color;
    C79CRTAudioCue cue;
    uint32_t wait_ms;
    uint16_t interval_ms;
    const char *text;
} ReferenceAction;

static C79CRTStatus enqueue_prompt(C79CRTDisplay *display)
{
    C79CRTStatus status = c79crt_display_set_style(
        display, C79CRT_COLOR_INPUT, C79CRT_COLOR_BACKGROUND, 0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(display, ">");
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(display);
    }
    return status;
}

static C79CRTStatus enqueue_actions(
    C79CRTDisplay *display,
    const ReferenceAction *actions,
    size_t count
)
{
    size_t index;
    for (index = 0U; index < count; ++index) {
        C79CRTStatus status = C79CRT_STATUS_OK;
        const ReferenceAction *action = &actions[index];
        if (action->type == REF_ACTION_WAIT) {
            status = c79crt_display_wait(display, action->wait_ms);
        } else if (action->type == REF_ACTION_CUE) {
            status = c79crt_display_audio_cue(display, action->cue);
        } else {
            status = c79crt_display_set_style(
                display, action->color, C79CRT_COLOR_BACKGROUND, 0U
            );
            if (status == C79CRT_STATUS_OK) {
                status = action->interval_ms == 0U ?
                    c79crt_display_write(display, action->text) :
                    c79crt_display_type(
                        display, action->text, action->interval_ms
                    );
            }
            if (status == C79CRT_STATUS_OK) {
                status = c79crt_display_newline(display);
            }
        }
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
    }
    return enqueue_prompt(display);
}

static void normalize(const char *input, char output[96])
{
    size_t length = 0U;
    while (input != NULL && *input != '\0' && length + 1U < 96U) {
        unsigned char character = (unsigned char)*input++;
        if (character == '\t') {
            character = ' ';
        }
        output[length++] = (char)tolower(character);
    }
    while (length > 0U && output[length - 1U] == ' ') {
        --length;
    }
    output[length] = '\0';
}

void c79crt_reference_session_init(C79CRTReferenceSession *session)
{
    if (session != NULL) {
        session->state = C79CRT_REFERENCE_EXPECT_START;
    }
}

C79CRTStatus c79crt_reference_session_execute(
    C79CRTReferenceSession *session,
    C79CRTDisplay *display,
    const char *command,
    int *out_handled
)
{
    char normalized[96];
    static const ReferenceAction start_actions[] = {
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CONTACT, 0U, 0U, NULL},
        {REF_ACTION_WAIT, 0, 0, 180U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 14U,
            "No var detected. Supply=DC Freq=n/a Stable=yes."},
        {REF_ACTION_WAIT, 0, 0, 260U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_SUCCESS, 0, 0U, 20U,
            "Ready to receive."}
    };
    static const ReferenceAction port_query_actions[] = {
        {REF_ACTION_WAIT, 0, 0, 180U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 16U,
            "Port 21 is currently closed."}
    };
    static const ReferenceAction port_open_actions[] = {
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CONTACT, 0U, 0U, NULL},
        {REF_ACTION_WAIT, 0, 0, 330U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_SUCCESS, 0, 0U, 16U,
            "Port 21 has been opened."}
    };
    static const ReferenceAction ping_actions[] = {
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CHECKING, 0U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 12U,
            "Pinging 275.6.92.157 with 64 bits of data."},
        {REF_ACTION_WAIT, 0, 0, 420U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 10U,
            "Reply from 275.6.92.157: Bits=64 Time=12ms"},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 10U,
            "Sent=1 Received=1 Lost=0 AvgTime=12ms"},
        {REF_ACTION_WAIT, 0, 0, 210U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 12U,
            "FTP connection request at PORT 21 from 275.6.92.157. Accept y/n ?"}
    };
    static const ReferenceAction transfer_actions[] = {
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CONTACT, 0U, 0U, NULL},
        {REF_ACTION_WAIT, 0, 0, 360U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_SUCCESS, 0, 0U, 18U,
            "Connection established."},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 18U,
            "Downloading data..."},
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CHECKING, 0U, 0U, NULL},
        {REF_ACTION_WAIT, 0, 0, 720U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_SUCCESS, 0, 0U, 20U,
            "Download complete."},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 18U,
            "Upload ready."},
        {REF_ACTION_WAIT, 0, 0, 300U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_ERROR, 0, 0U, 10U,
            "Transfer in progress: Len=5512 Header=INT32 [ FAIL ]"},
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_FAULT, 0U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_CRITICAL, 0, 0U, 9U,
            "FAILURE IN: HCZ_079_PMS, error 02A91 HEX."},
        {REF_ACTION_TEXT, C79CRT_COLOR_CRITICAL, 0, 0U, 9U,
            "EndOfStreamException"},
        {REF_ACTION_TEXT, C79CRT_COLOR_CRITICAL, 0, 0U, 9U,
            "Read index out of range (expected 4, received 689)"},
        {REF_ACTION_WAIT, 0, 0, 560U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 12U,
            "Automated exception handling active. Buffer array resized."},
        {REF_ACTION_TEXT, C79CRT_COLOR_DEFAULT_TEXT, 0, 0U, 12U,
            "New firmware version available. Updating..."},
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CHECKING, 0U, 0U, NULL},
        {REF_ACTION_WAIT, 0, 0, 840U, 0U, NULL},
        {REF_ACTION_CUE, 0, C79CRT_AUDIO_CONFIRM, 0U, 0U, NULL},
        {REF_ACTION_TEXT, C79CRT_COLOR_SUCCESS, 0, 0U, 20U, "Complete."}
    };
    const ReferenceAction *actions = NULL;
    size_t count = 0U;

    if (session == NULL || display == NULL || command == NULL ||
        out_handled == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_handled = 0;
    normalize(command, normalized);
    if (strcmp(normalized, "reference reset") == 0) {
        session->state = C79CRT_REFERENCE_EXPECT_START;
        *out_handled = 1;
        return enqueue_prompt(display);
    }
    if (strcmp(normalized, "reference help") == 0) {
        static const ReferenceAction help_action[] = {
            {REF_ACTION_TEXT, C79CRT_COLOR_DIM_TEXT, 0, 0U, 8U,
                "REFERENCE SCRIPT: start -> port 21 -> port open 21 -> ping -> y"}
        };
        *out_handled = 1;
        return enqueue_actions(display, help_action, 1U);
    }
    switch (session->state) {
        case C79CRT_REFERENCE_EXPECT_START:
            if (strcmp(normalized, "start psu_pms_res.s") == 0 ||
                strcmp(normalized, "start") == 0) {
                actions = start_actions;
                count = sizeof(start_actions) / sizeof(start_actions[0]);
                session->state = C79CRT_REFERENCE_EXPECT_PORT_QUERY;
            }
            break;
        case C79CRT_REFERENCE_EXPECT_PORT_QUERY:
            if (strcmp(normalized, "port 21") == 0) {
                actions = port_query_actions;
                count = sizeof(port_query_actions) /
                    sizeof(port_query_actions[0]);
                session->state = C79CRT_REFERENCE_EXPECT_PORT_OPEN;
            }
            break;
        case C79CRT_REFERENCE_EXPECT_PORT_OPEN:
            if (strcmp(normalized, "port open 21") == 0) {
                actions = port_open_actions;
                count = sizeof(port_open_actions) /
                    sizeof(port_open_actions[0]);
                session->state = C79CRT_REFERENCE_EXPECT_PING;
            }
            break;
        case C79CRT_REFERENCE_EXPECT_PING:
            if (strncmp(normalized, "ping ", 5U) == 0 ||
                strcmp(normalized, "ping") == 0) {
                actions = ping_actions;
                count = sizeof(ping_actions) / sizeof(ping_actions[0]);
                session->state = C79CRT_REFERENCE_EXPECT_ACCEPT;
            }
            break;
        case C79CRT_REFERENCE_EXPECT_ACCEPT:
            if (strcmp(normalized, "y") == 0 ||
                strcmp(normalized, "yes") == 0) {
                actions = transfer_actions;
                count = sizeof(transfer_actions) /
                    sizeof(transfer_actions[0]);
                session->state = C79CRT_REFERENCE_COMPLETE;
            }
            break;
        case C79CRT_REFERENCE_COMPLETE:
            break;
        default:
            return C79CRT_STATUS_INTERNAL_INVARIANT;
    }
    if (actions == NULL) {
        return C79CRT_STATUS_OK;
    }
    *out_handled = 1;
    return enqueue_actions(display, actions, count);
}
