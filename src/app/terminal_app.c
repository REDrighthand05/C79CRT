#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/app.h"

#include "c79crt/adapter.h"
#include "c79crt/crt.h"
#include "c79crt/display.h"
#include "c79crt/input.h"
#include "c79crt/reference_session.h"
#include "c79crt/render.h"
#include "test_shell.h"
#include "win32_pipe_server.h"
#include "win32_pipe_v3_server.h"
#include "win32_platform.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define C79CRT_APP_INPUT_EVENT_CAPACITY 16U

struct C79CRTApp {
    const C79CRTProfile *profile;
    C79CRTDisplay *display;
    C79CRTRenderer *renderer;
    C79CRTCompositor *compositor;
    C79CRTWin32Platform *platform;
    C79CRTPipeServer *pipe_server;
    C79CRTPipeV3Server *pipe_v3_server;
    C79CRTInputLine editor;
    C79CRTReferenceSession reference_session;
    uint64_t last_time_ms;
    int host_connected;
    int enable_audio;
    int snapshot_active;
    C79CRTBootSceneId boot_scene_id;
    C79CRTInputEvent input_events[C79CRT_APP_INPUT_EVENT_CAPACITY];
    size_t input_event_head;
    size_t input_event_tail;
    size_t input_event_count;
    uint64_t next_input_sequence;
    uint32_t target_fps;
    uint32_t audio_volume;
    int forward_input;
    int close_after_v3_disconnect;
};

static C79CRTStatus prepare_semantic_submission(C79CRTApp *app);

static C79CRTStatus push_input_event(
    C79CRTApp *app,
    C79CRTInputEventType type,
    const char *text
)
{
    C79CRTInputEvent *event;
    size_t length = text != NULL ? strlen(text) : 0U;
    if (app == NULL || length > C79CRT_DEVICE_TEXT_MAX) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    if (app->input_event_count >= C79CRT_APP_INPUT_EVENT_CAPACITY) {
        return C79CRT_STATUS_QUEUE_FULL;
    }
    event = &app->input_events[app->input_event_tail];
    memset(event, 0, sizeof(*event));
    event->struct_size = sizeof(*event);
    event->type = (uint32_t)type;
    event->sequence = ++app->next_input_sequence;
    event->text_length = (uint16_t)length;
    if (length != 0U) {
        memcpy(event->text, text, length);
    }
    event->text[length] = '\0';
    app->input_event_tail =
        (app->input_event_tail + 1U) % C79CRT_APP_INPUT_EVENT_CAPACITY;
    ++app->input_event_count;
    return C79CRT_STATUS_OK;
}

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

static C79CRTStatus end_snapshot(C79CRTApp *app, int enqueue_prompt)
{
    if (!app->snapshot_active) {
        return C79CRT_STATUS_INVALID_OPCODE;
    }
    app->snapshot_active = 0;
    return enqueue_prompt ?
        c79crt_shell_enqueue_prompt(app->display) : C79CRT_STATUS_OK;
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
            status = end_snapshot(app, 1);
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

static C79CRTStatus enqueue_v3_text(
    C79CRTApp *app,
    C79CRTColor color,
    const char *text,
    uint16_t interval_ms
)
{
    C79CRTStatus status = prepare_semantic_submission(app);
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
    return status;
}

static C79CRTStatus send_v3_event(
    C79CRTApp *app,
    C79CRTPipeV3MessageType type,
    uint32_t request_id,
    const char *text
)
{
    C79CRTPipeV3Message message;
    C79CRTStatus status;
    if (app->pipe_v3_server == NULL ||
        !c79crt_pipe_v3_server_connected(app->pipe_v3_server)) {
        return C79CRT_STATUS_OK;
    }
    memset(&message, 0, sizeof(message));
    message.type = type;
    message.request_id = request_id;
    message.color = C79CRT_COLOR_DEFAULT_TEXT;
    message.severity = type == C79CRT_V3_ERROR ?
        C79CRT_SEVERITY_ERROR : C79CRT_SEVERITY_OK;
    status = c79crt_pipe_v3_message_set_text(
        &message, text != NULL ? text : ""
    );
    return status == C79CRT_STATUS_OK ?
        c79crt_pipe_v3_server_send(app->pipe_v3_server, &message) : status;
}

static C79CRTStatus poll_pipe_v3_messages(C79CRTApp *app)
{
    unsigned int count;
    if (app->pipe_v3_server == NULL) {
        return C79CRT_STATUS_OK;
    }
    for (count = 0U; count < 8U; ++count) {
        C79CRTPipeV3Message message;
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_v3_server_poll(
            app->pipe_v3_server, &message, &has_message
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
        switch (message.type) {
            case C79CRT_V3_HEARTBEAT:
                status = send_v3_event(
                    app, C79CRT_V3_HEARTBEAT, message.request_id, "alive"
                );
                break;
            case C79CRT_V3_TEXT:
                status = enqueue_v3_text(
                    app, message.color, message.text, 0U
                );
                break;
            case C79CRT_V3_STATUS:
                status = c79crt_app_submit_status(
                    app, message.text, message.severity
                );
                break;
            case C79CRT_V3_PROGRESS:
                status = c79crt_app_submit_progress(
                    app, message.text, message.value_a, message.value_b
                );
                break;
            case C79CRT_V3_ALERT:
                status = c79crt_app_submit_alert(
                    app, message.severity, message.text
                );
                break;
            case C79CRT_V3_SNAPSHOT_BEGIN:
                status = begin_snapshot(app);
                break;
            case C79CRT_V3_SNAPSHOT_END:
                status = end_snapshot(app, 0);
                break;
            case C79CRT_V3_PROMPT:
                status = c79crt_app_request_prompt(app, message.text);
                break;
            case C79CRT_V3_REQUEST:
                status = send_v3_event(
                    app,
                    C79CRT_V3_ERROR,
                    message.request_id,
                    "request not implemented by generic terminal"
                );
                break;
            case C79CRT_V3_RECONNECT:
                status = c79crt_app_reset_snapshot(app);
                break;
            case C79CRT_V3_CLOSE:
                status = send_v3_event(
                    app, C79CRT_V3_CLOSE, message.request_id,
                    "terminal closing"
                );
                if (status == C79CRT_STATUS_OK) {
                    app->close_after_v3_disconnect = 1;
                }
                break;
            default:
                status = C79CRT_STATUS_INVALID_OPCODE;
                break;
        }
        if (status != C79CRT_STATUS_OK) {
            return status;
        }
    }
    return C79CRT_STATUS_OK;
}

static const C79CRTProfile *select_profile(const char *id)
{
    const C79CRTProfile *profile = c79crt_profile_find(id);
    return profile != NULL ? profile : c79crt_profile_exidy();
}

static C79CRTStatus app_enqueue_boot(C79CRTApp *app)
{
    C79CRTBootReport report = {1, 1, 1, 1, 1, 0};
    C79CRTStatus status;

    report.host_connected = app->host_connected;
    app->snapshot_active = 0;
    c79crt_reference_session_init(&app->reference_session);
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
    if (status == C79CRT_STATUS_OK &&
        app->boot_scene_id == C79CRT_BOOT_SCENE_REFERENCE) {
        int handled = 0;
        status = c79crt_reference_session_execute(
            &app->reference_session, app->display, command, &handled
        );
        if (status != C79CRT_STATUS_OK || handled) {
            return status;
        }
    }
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
                strcmp(app->profile->id, "operator") == 0 ?
                    c79crt_profile_demonstration() :
                    c79crt_profile_operator()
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
            if (app->forward_input) {
                (void)push_input_event(
                    app, C79CRT_INPUT_EVENT_WINDOW_CLOSED, NULL
                );
            }
            (void)send_v3_event(
                app, C79CRT_V3_CLOSE, 0U, "window closed"
            );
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
            C79CRTStatus status;
            if (event.character == 27U &&
                (app->forward_input ||
                 c79crt_pipe_v3_server_connected(app->pipe_v3_server))) {
                status = push_input_event(
                    app, C79CRT_INPUT_EVENT_CANCELLED, NULL
                );
                if (status != C79CRT_STATUS_OK) {
                    return status;
                }
                status = send_v3_event(
                    app, C79CRT_V3_INPUT_CANCELLED, 0U, ""
                );
                if (status != C79CRT_STATUS_OK) {
                    return status;
                }
            }
            status = c79crt_input_line_handle(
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
                if (app->forward_input ||
                    c79crt_pipe_v3_server_connected(app->pipe_v3_server)) {
                    status = c79crt_display_leave_input(app->display);
                    if (status == C79CRT_STATUS_OK) {
                        status = push_input_event(
                            app,
                            C79CRT_INPUT_EVENT_COMMAND_SUBMITTED,
                            command
                        );
                    }
                    if (status == C79CRT_STATUS_OK) {
                        status = send_v3_event(
                            app,
                            C79CRT_V3_COMMAND_SUBMITTED,
                            (uint32_t)app->next_input_sequence,
                            command
                        );
                    }
                    if (status == C79CRT_STATUS_OK) {
                        status = c79crt_shell_enqueue_prompt(app->display);
                    }
                } else {
                    status = handle_command(app, command);
                }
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
    app->forward_input = config != NULL ? config->forward_input : 0;
    app->target_fps = config != NULL && config->target_fps != 0U ?
        config->target_fps : 60U;
    app->audio_volume = config != NULL ? config->audio_volume : 100U;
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
    if (status == C79CRT_STATUS_OK && config != NULL &&
        config->enable_pipe_v3) {
        status = c79crt_pipe_v3_server_create(
            config->pipe_v3_name, &app->pipe_v3_server
        );
    }
    if (status != C79CRT_STATUS_OK) {
        c79crt_pipe_v3_server_destroy(app->pipe_v3_server);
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
    c79crt_reference_session_init(&app->reference_session);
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
        c79crt_pipe_v3_server_destroy(app->pipe_v3_server);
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
    status = poll_pipe_v3_messages(app);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (app->close_after_v3_disconnect &&
        !c79crt_pipe_v3_server_connected(app->pipe_v3_server)) {
        c79crt_win32_request_close(app->platform);
        return C79CRT_STATUS_OK;
    }
    status = c79crt_display_update(app->display, delta_ms, now_ms);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    if (c79crt_display_take_critical_event(app->display)) {
        c79crt_compositor_trigger_desync(app->compositor, 120U);
    }
    {
        C79CRTAudioCue cue = c79crt_display_take_audio_cue(app->display);
        (void)c79crt_display_take_bell(app->display);
        if (cue != C79CRT_AUDIO_NONE && app->enable_audio) {
            c79crt_win32_play_audio(
                app->platform, cue, app->audio_volume
            );
        }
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
    if (c79crt_win32_is_minimized(app->platform)) {
        return C79CRT_STATUS_OK;
    }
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
    uint64_t next_frame_ms;
    uint32_t frame_remainder = 0U;
    if (app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    next_frame_ms = c79crt_win32_now_ms(app->platform);
    while (c79crt_app_is_running(app) && status == C79CRT_STATUS_OK) {
        uint64_t now_ms;
        status = c79crt_app_tick(app);
        if (c79crt_win32_is_minimized(app->platform)) {
            Sleep(50U);
            next_frame_ms = c79crt_win32_now_ms(app->platform);
            frame_remainder = 0U;
        } else {
            uint32_t frame_step_ms;
            frame_remainder += 1000U;
            frame_step_ms = frame_remainder / app->target_fps;
            frame_remainder %= app->target_fps;
            next_frame_ms += frame_step_ms;
            now_ms = c79crt_win32_now_ms(app->platform);
            if (next_frame_ms > now_ms) {
                Sleep((DWORD)(next_frame_ms - now_ms));
            } else if (now_ms - next_frame_ms > 250U) {
                /* Do not attempt to replay a large backlog after a stall. */
                next_frame_ms = now_ms;
                frame_remainder = 0U;
            } else {
                Sleep(0U);
            }
        }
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

static C79CRTStatus prepare_semantic_submission(C79CRTApp *app)
{
    C79CRTStatus status;
    if (app == NULL) {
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
    return c79crt_display_leave_input(app->display);
}

static C79CRTStatus enqueue_semantic_line(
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
    status = prepare_semantic_submission(app);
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
    return status;
}

C79CRTStatus c79crt_app_submit_status(
    C79CRTApp *app,
    const char *label,
    C79CRTSeverity severity
)
{
    C79CRTStatus status;
    if (app == NULL || label == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    status = prepare_semantic_submission(app);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            app->display,
            C79CRT_COLOR_DEFAULT_TEXT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(app->display, label);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(app->display, " ");
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_status(app->display, severity);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_newline(app->display);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_audio_cue(
            app->display,
            severity == C79CRT_SEVERITY_OK ? C79CRT_AUDIO_CONFIRM :
            severity == C79CRT_SEVERITY_WARNING ? C79CRT_AUDIO_WARNING :
            C79CRT_AUDIO_FAULT
        );
    }
    return status;
}

C79CRTStatus c79crt_app_submit_progress(
    C79CRTApp *app,
    const char *label,
    uint32_t completed,
    uint32_t total
)
{
    char text[C79CRT_DEVICE_TEXT_MAX + 1U];
    uint32_t percent;
    int written;
    if (app == NULL || label == NULL || total == 0U || completed > total) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    percent = (uint32_t)(((uint64_t)completed * 100U) / total);
    written = snprintf(
        text, sizeof(text), "%s [%3u%%]", label, (unsigned int)percent
    );
    if (written < 0 || (size_t)written >= sizeof(text)) {
        return C79CRT_STATUS_TEXT_TOO_LONG;
    }
    return enqueue_semantic_line(
        app,
        completed == total ? C79CRT_COLOR_SUCCESS :
            C79CRT_COLOR_DEFAULT_TEXT,
        text,
        0U
    );
}

C79CRTStatus c79crt_app_submit_alert(
    C79CRTApp *app,
    C79CRTSeverity severity,
    const char *text
)
{
    if (app == NULL || text == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return c79crt_app_submit_status(app, text, severity);
}

C79CRTStatus c79crt_app_request_prompt(
    C79CRTApp *app,
    const char *prompt
)
{
    C79CRTStatus status;
    const char *value = prompt != NULL ? prompt : ">";
    if (app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    status = prepare_semantic_submission(app);
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_set_style(
            app->display,
            C79CRT_COLOR_INPUT,
            C79CRT_COLOR_BACKGROUND,
            0U
        );
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_write(app->display, value);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_display_enter_input(app->display);
    }
    return status;
}

C79CRTStatus c79crt_app_poll_input_event(
    C79CRTApp *app,
    C79CRTInputEvent *out_event,
    int *out_has_event
)
{
    if (app == NULL || out_event == NULL || out_has_event == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_has_event = 0;
    if (app->input_event_count == 0U) {
        return C79CRT_STATUS_OK;
    }
    *out_event = app->input_events[app->input_event_head];
    app->input_event_head =
        (app->input_event_head + 1U) % C79CRT_APP_INPUT_EVENT_CAPACITY;
    --app->input_event_count;
    *out_has_event = 1;
    return C79CRT_STATUS_OK;
}

C79CRTStatus c79crt_app_reset_snapshot(C79CRTApp *app)
{
    C79CRTStatus status;
    if (app == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    status = c79crt_display_reset(app->display, app->last_time_ms);
    if (status == C79CRT_STATUS_OK) {
        c79crt_compositor_reset(app->compositor, 0xC7905A9EU);
        c79crt_input_line_init(&app->editor);
        app->snapshot_active = 0;
        status = c79crt_shell_enqueue_prompt(app->display);
    }
    return status;
}

C79CRTStatus c79crt_app_query_capabilities(
    const C79CRTApp *app,
    C79CRTCapabilities *out_capabilities
)
{
    uint32_t requested_size;
    size_t profile_id_length;
    if (app == NULL || out_capabilities == NULL ||
        out_capabilities->struct_size < sizeof(C79CRTCapabilities)) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    requested_size = out_capabilities->struct_size;
    memset(out_capabilities, 0, sizeof(*out_capabilities));
    out_capabilities->struct_size = requested_size;
    out_capabilities->api_version = C79CRT_DEVICE_API_VERSION;
    out_capabilities->feature_flags =
        C79CRT_CAP_TEXT | C79CRT_CAP_STATUS | C79CRT_CAP_PROGRESS |
        C79CRT_CAP_ALERT | C79CRT_CAP_PROMPT | C79CRT_CAP_INPUT_EVENTS |
        C79CRT_CAP_SNAPSHOT | C79CRT_CAP_SEMANTIC_AUDIO;
    out_capabilities->columns = (uint32_t)app->profile->columns;
    out_capabilities->rows = (uint32_t)app->profile->rows;
    out_capabilities->semantic_color_count = C79CRT_PALETTE_SIZE;
    out_capabilities->input_event_capacity =
        C79CRT_APP_INPUT_EVENT_CAPACITY;
    memcpy(
        out_capabilities->device_id,
        "com.redrighthand05.c79crt",
        sizeof("com.redrighthand05.c79crt")
    );
    profile_id_length = strlen(app->profile->id);
    if (profile_id_length >= sizeof(out_capabilities->profile_id)) {
        profile_id_length = sizeof(out_capabilities->profile_id) - 1U;
    }
    memcpy(
        out_capabilities->profile_id,
        app->profile->id,
        profile_id_length
    );
    out_capabilities->profile_id[profile_id_length] = '\0';
    return C79CRT_STATUS_OK;
}

const char *c79crt_app_profile_id(const C79CRTApp *app)
{
    return app != NULL ? app->profile->id : "";
}
