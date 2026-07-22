#ifndef C79CRT_TEST_SHELL_H
#define C79CRT_TEST_SHELL_H

#include "c79crt/display.h"
#include "c79crt/status.h"

typedef enum {
    C79CRT_SHELL_ACTION_NONE = 0,
    C79CRT_SHELL_ACTION_REBOOT,
    C79CRT_SHELL_ACTION_TOGGLE_PROFILE,
    C79CRT_SHELL_ACTION_SELECT_C79_SCENE,
    C79CRT_SHELL_ACTION_SELECT_REFERENCE_SCENE,
    C79CRT_SHELL_ACTION_EXIT
} C79CRTShellAction;

C79CRTStatus c79crt_shell_execute(
    C79CRTDisplay *display,
    const char *command,
    C79CRTShellAction *out_action
);
C79CRTStatus c79crt_shell_enqueue_prompt(C79CRTDisplay *display);

#endif
