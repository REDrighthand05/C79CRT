#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/app.h"

#include "c79crt/adapter.h"
#include "c79crt/crt.h"
#include "c79crt/display.h"
#include "c79crt/input.h"
#include "c79crt/render.h"
#include "test_shell.h"
#include "win32_pipe_server.h"
#include "win32_platform.h"

#include <stdlib.h>
#include <string.h>

struct C79CRTApp {
    const C79CRTProfile *profile;
    C79CRTDisplay *display;
    C79CRTRenderer *renderer;
    C79CRTCompositor *compositor;
    C79CRTWin32Platform *platform;
    C79CRTPipeServer *pipe_server;
    C79CRTInputLine editor;
    uint64_t last_time_ms;
    int host_connected;
    int enable_audio;
    int snapshot_active;
    C79CRTBootSceneId boot_scene_id;
};

static C79CRTStatus begin_snapshot(C79CRTApp *app)
{
    C79CRTStatus status = c79crt_display_reset(
        app->display, app->last_time_ms
    );
    if (status == C79CRT_STATUS_OK) {
        c79crt_compositor_reset(app->compositor, 0xC7905A9EU);
        c79crt_input_line_init(&app->editor);
        status = c79crt_display_set_cursor(
            app->display,
            app->profile->boot_origin_x,
            app->profile->boot_origin_y
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            app->display,
            C79CRT_COLOR_DEFAULT_TEXT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        app->snapshot_active = 1;
    }
    return status;
}

static C79CRTStatus append_snapshot_text(
    C79CRTApp *app,
    const C79CRTPipeMessage *message
)
{
    C79CRTStatus status = c79crt_display_set_style(
        app->display,
        message->color,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    if (status == C79CRT_STATUS_OK) {
        status = message->interval_ms == 0U ?
            c79crt_display_write(app->display, message->text) :
            c79crt_display_type(
                app->display, message->text, message->interval_ms
            );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(app->display);
    }
    return status;
}

static C79CRTStatus end_snapshot(C79CRTApp *app)
{
    if (!app->snapshot_active) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    app->snapshot_active = 0;
    return c79crt_shell_enqueue_prompt(app->display);
}

static C79CRTStatus poll_pipe_messages(C79CRTApp *app)
{
    unsigned int count;
    if (app->pipe_server == NULL) {
        return C79CRT_STATUS_OK;
    }
    for (count = 0U; count < 4U; ++count) {
        C79CRTPipeMessage message;
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_server_poll(
            app->pipe_server, &message, &has_message
        );
        if (status == C79CRT_STATUS_ABI_MISMATCH ||
            status == C79CRT_STATUS_INVALID_OPCODE) {
            return C79CRT_STATUS_OK;
        }
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
        if (!has_message) {
            break;
        }
        if (message.type == C79CRT_PIPE_MESSAGE_SNAPSHOT_BEGIN) {
            status = begin_snapshot(app);
        } else if (message.type == C79CRT_PIPE_MESSAGE_SNAPSHOT_END) {
            status = end_snapshot(app);
        } else if (app->snapshot_active) {
            status = append_snapshot_text(app, &message);
        } else {
            status = c79crt_app_submit_text(
                app, message.color, message.text, message.interval_ms
            );
        }
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
    }
    return C79CRT_STATUS_OK;
}

static const C79CRTProfile *select_profile(const char *id)
{
    if (id != NULL && strcmp(id, "clean") == 0) {
        return c79crt_profile_clean();
    }
    return c79crt_profile_exidy();
}

static C79CRTStatus app_enqueue_boot(C79CRTApp *app)
{
    C79CRTBootReport report = {1, 1, 1, 1, 1, 0};
    C79CRTStatus status;

    report.host_connected = app->host_connected;
    app->snapshot_active = 0;
    status = c79crt_display_reset(app->display, app->last_time_ms);
    if (status == C79CRT_STATUS_OK) {
        c79crt_compositor_reset(app->compositor, 0xC7901978U);
        c79crt_input_line_init(&app->editor);
        status = c79crt_adapter_enqueue_boot_scene(
            app->display, &report, app->boot_scene_id
        );
    }
    return status;
}

static C79CRTStatus app_replace_profile(
    C79CRTApp *app,
    const C79CRTProfile *profile
)
{
    C79CRTDisplay *new_display = NULL;
    C79CRTRenderer *new_renderer = NULL;
    C79CRTCompositor *new_compositor = NULL;
    C79CRTStatus status;

    status = c79crt_display_create(profile, &new_display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &new_renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(profile, &new_compositor);
    }
    if (status != C79CRT_STATUS_OK) {
        c79crt_compositor_destroy(new_compositor);
        c79crt_renderer_destroy(new_renderer);
        c79crt_display_destroy(new_display);
        return status;
    }

    c79crt_compositor_destroy(app->compositor);
    c79crt_renderer_destroy(app->renderer);
    c79crt_display_destroy(app->display);
    app->profile = profile;
    app->display = new_display;
    app->renderer = new_renderer;
    app->compositor = new_compositor;
    return app_enqueue_boot(app);
}

static C79CRTStatus app_replace_boot_scene(
    C79CRTApp *app,
    C79CRTBootSceneId scene_id
)
{
    app->boot_scene_id = scene_id;
    return app_enqueue_boot(app);
}

static C79CRTStatus handle_command(
    C79CRTApp *app,
    const char *command
)
{
    C79CRTShellAction action;
    C79CRTStatus status;

    status = c79crt_display_leave_input(app->display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_shell_execute(app->display, command, &action);
    }
    if (status != C79CRT_STATUS_OK) {
        return status;
    }

    switch (action) {
        case C79CRT_SHELL_ACTION_NONE:
            return c79crt_shell_enqueue_prompt(app->display);
        case C79CRT_SHELL_ACTION_REBOOT:
            return app_enqueue_boot(app);
        case C79CRT_SHELL_ACTION_TOGGLE_PROFILE:
            return app_replace_profile(
                app,
                strcmp(app->profile->id, "exidy") == 0 ?
                    c79crt_profile_clean() : c79crt_profile_exidy()
            );
        case C79CRT_SHELL_ACTION_SELECT_C79_SCENE:
            return app_replace_boot_scene(app, C79CRT_BOOT_SCENE_C79);
        case C79CRT_SHELL_ACTION_SELECT_REFERENCE_SCENE:
            return app_replace_boot_scene(app, C79CRT_BOOT_SCENE_REFERENCE);
        case C79CRT_SHELL_ACTION_EXIT:
            c79crt_win32_request_close(app->platform);
            return C79CRT_STATUS_OK;
        default:
            return C79CRT_STATUS_INTERNAL_INVARIANT;
    }
}

static C79CRTStatus handle_platform_events(C79CRTApp *app, uint64_t now_ms)
{
    C79CRTPlatformEvent event;
    while (c79crt_win32_poll_event(app->platform, &event)) {
        if (event.type == C79CRT_PLATFORM_EVENT_CLOSE) {
            return C79CRT_STATUS_OK;
        }
        if (event.type == C79CRT_PLATFORM_EVENT_REBOOT) {
            C79CRTStatus status = app_enqueue_boot(app);
            if (status != C79CRT_STATUS_OK) {
                return status;
            }
            continue;
        }
        if (event.type == C79CRT_PLATFORM_EVENT_FULLSCREEN) {
            c79crt_win32_toggle_fullscreen(app->platform);
            continue;
        }
        if (event.type == C79CRT_PLATFORM_EVENT_CHARACTER &&
            c79crt_display_input_mode(app->display) &&
            app->editor.active) {
            char command[C79CRT_INPUT_CAPACITY];
            int submitted = 0;
            C79CRTStatus status = c79crt_input_line_handle(
                &app->editor,
                c79crt_display_screen_internal(app->display),
                event.character,
                now_ms,
                command,
                sizeof(command),
                &submitted
            );
            if (status == C79CRT_STATUS_TEXT_TOO_LONG) {
                if (app->enable_audio) {
                    c79crt_win32_bell(app->platform);
                }
                continue;
            }
            if (status != C79CRT_STATUS_OK) {
                return status;
            }
            if (submitted) {
                status = handle_command(app, command);
                if (status != C79CRT_STATUS_OK) {
                    return status;
                }
            }
        }
    }
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_app_create(
    const C79CRTAppConfig *config,
    C79CRTApp **out_app
)
{
    C79CRTApp *app;
    C79CRTStatus status;
    const char *title;

    if (out_app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_app = NULL;
    app = (C79CRTApp *)calloc(1U, sizeof(*app));
    if (app == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    app->profile = select_profile(config != NULL ? config->profile_id : NULL);
    app->host_connected = config != NULL ? config->host_connected : 0;
    app->enable_audio = config != NULL ? config->enable_audio : 0;
    app->boot_scene_id = config != NULL ? config->boot_scene_id :
        C79CRT_BOOT_SCENE_C79;
    title = config != NULL && config->title != NULL ?
        config->title : "C79 CRT Terminal";

    status = c79crt_display_create(app->profile, &app->display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(app->profile, &app->renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_create(app->profile, &app->compositor);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_win32_create(
            app->profile, title, &app->platform
        );
    }
    if (status == C79CRT_STATUS_OK && config != NULL &&
        config->enable_pipe) {
        status = c79crt_pipe_server_create(
            config->pipe_name, &app->pipe_server
        );
    }
    if (status != C79CRT_STATUS_OK) {
        c79crt_pipe_server_destroy(app->pipe_server);
        c79crt_win32_destroy(app->platform);
        c79crt_compositor_destroy(app->compositor);
        c79crt_renderer_destroy(app->renderer);
        c79crt_display_destroy(app->display);
        free(app);
        return status;
    }

    app->last_time_ms = c79crt_win32_now_ms(app->platform);
    c79crt_input_line_init(&app->editor);
    status = app_enqueue_boot(app);
    if (status != C79CRT_STATUS_OK) {
        c79crt_app_destroy(app);
        return status;
    }
    *out_app = app;
    return C79CRT_STATUS_OK;
}

void c79crt_app_destroy(C79CRTApp *app)
{
    if (app != NULL) {
        c79crt_pipe_server_destroy(app->pipe_server);
        c79crt_win32_destroy(app->platform);
        c79crt_compositor_destroy(app->compositor);
        c79crt_renderer_destroy(app->renderer);
        c79crt_display_destroy(app->display);
        free(app);
    }
}

C79CRTStatus c79crt_app_tick(C79CRTApp *app)
{
    uint64_t now_ms;
    uint64_t elapsed;
    uint32_t delta_ms;
    C79CRTStatus status;
    int cursor_visible;

    if (app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    c79crt_win32_pump(app->platform);
    if (!c79crt_win32_running(app->platform)) {
        return C79CRT_STATUS_OK;
    }
    now_ms = c79crt_win32_now_ms(app->platform);
    elapsed = now_ms >= app->last_time_ms ?
        now_ms - app->last_time_ms : 0U;
    delta_ms = elapsed > 100U ? 100U : (uint32_t)elapsed;
    app->last_time_ms = now_ms;

    status = handle_platform_events(app, now_ms);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    status = poll_pipe_messages(app);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    status = c79crt_display_update(app->display, delta_ms, now_ms);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (c79crt_display_take_critical_event(app->display)) {
        c79crt_compositor_trigger_desync(app->compositor, 120U);
    }
    if (c79crt_display_take_bell(app->display) && app->enable_audio) {
        c79crt_win32_bell(app->platform);
    }
    if (c79crt_display_input_mode(app->display) &&
        !app->editor.active) {
        status = c79crt_input_line_begin(
            &app->editor,
            c79crt_display_screen_internal(app->display)
        );
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
    }

    cursor_visible = c79crt_display_input_mode(app->display) &&
        app->editor.active && ((now_ms / 450U) & 1U) == 0U;
    status = c79crt_renderer_render(
        app->renderer,
        c79crt_display_screen(app->display),
        cursor_visible
    );
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_compositor_compose(
            app->compositor,
            c79crt_renderer_surface(app->renderer),
            delta_ms
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_win32_present(
            app->platform,
            c79crt_compositor_surface(app->compositor)
        );
    }
    return status;
}

C79CRTStatus c79crt_app_run(C79CRTApp *app)
{
    C79CRTStatus status = C79CRT_STATUS_OK;
    if (app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    while (c79crt_app_is_running(app) && status == C79CRT_STATUS_OK) {
        status = c79crt_app_tick(app);
        Sleep(1U);
    }
    return status;
}

int c79crt_app_is_running(const C79CRTApp *app)
{
    return app != NULL ? c79crt_win32_running(app->platform) : 0;
}

void c79crt_app_request_close(C79CRTApp *app)
{
    if (app != NULL) {
        c79crt_win32_request_close(app->platform);
    }
}

C79CRTStatus c79crt_app_submit_text(
    C79CRTApp *app,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
)
{
    C79CRTStatus status;
    if (app == NULL || text == NULL || color >= C79CRT_PALETTE_SIZE) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (app->editor.active) {
        status = c79crt_input_line_cancel(
            &app->editor,
            c79crt_display_screen_internal(app->display),
            app->last_time_ms
        );
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
        app->editor.active = 0;
    }
    status = c79crt_display_leave_input(app->display);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            app->display, color, C79CRT_COLOR_BACKGROUND, 0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = interval_ms == 0U ?
            c79crt_display_write(app->display, text) :
            c79crt_display_type(app->display, text, interval_ms);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(app->display);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_shell_enqueue_prompt(app->display);
    }
    return status;
}

const char *c79crt_app_profile_id(const C79CRTApp *app)
{
    return app != NULL ? app->profile->id : "";
}
