#ifndef C79CRT_APP_H
#define C79CRT_APP_H

#include "c79crt/profile.h"
#include "c79crt/boot_scene.h"
#include "c79crt/status.h"

#include <stdint.h>

typedef struct {
    const char *title;
    const char *profile_id;
    C79CRTBootSceneId boot_scene_id;
    int host_connected;
    int enable_audio;
    int enable_pipe;
    const char *pipe_name;
} C79CRTAppConfig;

typedef struct C79CRTApp C79CRTApp;

C79CRTStatus c79crt_app_create(
    const C79CRTAppConfig *config,
    C79CRTApp **out_app
);
void c79crt_app_destroy(C79CRTApp *app);
C79CRTStatus c79crt_app_tick(C79CRTApp *app);
C79CRTStatus c79crt_app_run(C79CRTApp *app);
int c79crt_app_is_running(const C79CRTApp *app);
void c79crt_app_request_close(C79CRTApp *app);
C79CRTStatus c79crt_app_submit_text(
    C79CRTApp *app,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
);
const char *c79crt_app_profile_id(const C79CRTApp *app);

#endif
