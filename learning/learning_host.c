#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "c79crt/pipe_v3_client.h"

#include <stdio.h>
#include <string.h>

/*
 * This is intentionally not a shell.  It is a fixed, read-only presenter for
 * eight introductory CRT lessons.  The only child programs it may start are
 * the fixed learning binaries named below; all source paths and line ranges
 * are also compiled into this file.  Do not turn command text received from
 * the CRT into a process invocation here.
 */

enum {
    C79CRT_LEARNING_CAPTURE_MAX = 4096U,
    C79CRT_LEARNING_LINE_MAX = 512U,
    C79CRT_LEARNING_TIMEOUT_MS = 10000U
};

typedef struct {
    C79CRTPipeV3Client *client;
    int verify_local;
    int failed;
} C79CRTLearningHost;

typedef enum {
    C79CRT_LESSON_SCREEN = 0,
    C79CRT_LESSON_OPCODE,
    C79CRT_LESSON_RUNTIME,
    C79CRT_LESSON_FONT,
    C79CRT_LESSON_RENDER,
    C79CRT_LESSON_CRT,
    C79CRT_LESSON_DLL,
    C79CRT_LESSON_PIPE
} C79CRTLessonId;

static void sanitize_line(char *text)
{
    size_t index;

    for (index = 0U; text[index] != '\0'; ++index) {
        unsigned char character = (unsigned char)text[index];
        if (character == '\r' || character == '\n') {
            text[index] = '\0';
            break;
        }
        if (character < 32U || character > 126U) {
            text[index] = ' ';
        }
    }
}

static C79CRTColor color_for_label(const char *label)
{
    if (strcmp(label, "TEST") == 0) {
        return C79CRT_COLOR_SUCCESS;
    }
    if (strcmp(label, "ERROR") == 0) {
        return C79CRT_COLOR_ERROR;
    }
    if (strcmp(label, "NEXT") == 0) {
        return C79CRT_COLOR_INPUT;
    }
    return C79CRT_COLOR_DEFAULT_TEXT;
}

static int emit(C79CRTLearningHost *host, const char *label, const char *text)
{
    C79CRTPipeV3Message message;
    char line[C79CRT_PIPE_V3_TEXT_MAX + 1U];
    int written;
    C79CRTStatus status;

    written = snprintf(line, sizeof(line), "[ %s ] %s", label, text);
    if (written < 0 || (size_t)written >= sizeof(line)) {
        host->failed = 1;
        return 0;
    }
    sanitize_line(line);
    (void)printf("%s\n", line);

    if (strcmp(label, "ERROR") == 0) {
        host->failed = 1;
    }

    if (host->verify_local) {
        return 1;
    }

    memset(&message, 0, sizeof(message));
    message.type = C79CRT_V3_TEXT;
    message.color = color_for_label(label);
    message.severity = strcmp(label, "ERROR") == 0 ?
        C79CRT_SEVERITY_ERROR : C79CRT_SEVERITY_OK;
    status = c79crt_pipe_v3_message_set_text(&message, line);
    if (status != C79CRT_STATUS_OK) {
        host->failed = 1;
        return 0;
    }
    status = c79crt_pipe_v3_client_send(host->client, &message);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "Pipe send failed: %s\n", c79crt_status_string(status));
        host->failed = 1;
        return 0;
    }
    return 1;
}

static int emit_snapshot_boundary(C79CRTLearningHost *host, C79CRTPipeV3MessageType type)
{
    C79CRTPipeV3Message message;
    C79CRTStatus status;

    if (host->verify_local) {
        return 1;
    }
    memset(&message, 0, sizeof(message));
    message.type = type;
    status = c79crt_pipe_v3_client_send(host->client, &message);
    if (status != C79CRT_STATUS_OK) {
        (void)fprintf(stderr, "Snapshot boundary failed: %s\n", c79crt_status_string(status));
        host->failed = 1;
        return 0;
    }
    return 1;
}

/* The transport sends READY followed by CAPABILITIES.  Consume that second
 * handshake frame before lesson traffic starts, so the host never mistakes a
 * device descriptor for a later input event. */
static int consume_capabilities(C79CRTLearningHost *host)
{
    unsigned int attempt;

    for (attempt = 0U; attempt < 100U; ++attempt) {
        C79CRTPipeV3Message message;
        int has_message = 0;
        C79CRTStatus status = c79crt_pipe_v3_client_poll(
            host->client, &message, &has_message
        );
        if (status != C79CRT_STATUS_OK) {
            (void)fprintf(stderr, "Capability read failed: %s\n",
                c79crt_status_string(status));
            host->failed = 1;
            return 0;
        }
        if (has_message && message.type == C79CRT_V3_CAPABILITIES) {
            return 1;
        }
        Sleep(1U);
    }
    (void)fprintf(stderr, "Terminal did not provide v3 capabilities.\n");
    host->failed = 1;
    return 0;
}

static void emit_excerpt(
    C79CRTLearningHost *host,
    const char *path,
    unsigned int first_line,
    unsigned int last_line
)
{
    FILE *file;
    char line[C79CRT_LEARNING_LINE_MAX];
    unsigned int line_number = 0U;

    file = fopen(path, "r");
    if (file == NULL) {
        (void)emit(host, "ERROR", "cannot read required lesson source");
        return;
    }
    (void)emit(host, "CODE", path);
    while (fgets(line, sizeof(line), file) != NULL) {
        ++line_number;
        if (line_number >= first_line && line_number <= last_line) {
            char numbered[C79CRT_LEARNING_LINE_MAX];
            sanitize_line(line);
            (void)snprintf(numbered, sizeof(numbered), "%u: %s", line_number, line);
            (void)emit(host, "CODE", numbered);
        }
    }
    (void)fclose(file);
}

static int executable_directory(char *output, size_t output_capacity)
{
    DWORD length = GetModuleFileNameA(NULL, output, (DWORD)output_capacity);
    char *separator;

    if (length == 0U || length >= output_capacity) {
        return 0;
    }
    separator = strrchr(output, '\\');
    if (separator == NULL) {
        return 0;
    }
    *separator = '\0';
    return 1;
}

static void run_fixed_program(
    C79CRTLearningHost *host,
    const char *program_name,
    const char *label,
    const char *fixed_argument
)
{
    SECURITY_ATTRIBUTES attributes;
    STARTUPINFOA startup;
    PROCESS_INFORMATION process;
    HANDLE read_pipe = NULL;
    HANDLE write_pipe = NULL;
    char directory[MAX_PATH];
    char command_line[MAX_PATH + 4U];
    char output[C79CRT_LEARNING_CAPTURE_MAX + 1U];
    DWORD exit_code = 1U;
    size_t used = 0U;

    if (!executable_directory(directory, sizeof(directory))) {
        (void)emit(host, "ERROR", "cannot locate lesson binaries");
        return;
    }
    if (snprintf(command_line, sizeof(command_line),
            fixed_argument != NULL ? "\"%s\\%s\" %s" : "\"%s\\%s\"",
            directory, program_name, fixed_argument) < 0) {
        (void)emit(host, "ERROR", "cannot prepare fixed lesson command");
        return;
    }

    memset(&attributes, 0, sizeof(attributes));
    attributes.nLength = sizeof(attributes);
    attributes.bInheritHandle = TRUE;
    if (!CreatePipe(&read_pipe, &write_pipe, &attributes, 0U) ||
        !SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0U)) {
        (void)emit(host, "ERROR", "cannot capture fixed lesson program output");
        if (read_pipe != NULL) {
            (void)CloseHandle(read_pipe);
        }
        if (write_pipe != NULL) {
            (void)CloseHandle(write_pipe);
        }
        return;
    }

    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdOutput = write_pipe;
    startup.hStdError = write_pipe;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    memset(&process, 0, sizeof(process));
    if (!CreateProcessA(
            NULL, command_line, NULL, NULL, TRUE, CREATE_NO_WINDOW,
            NULL, directory, &startup, &process
        )) {
        (void)CloseHandle(read_pipe);
        (void)CloseHandle(write_pipe);
        (void)emit(host, "ERROR", "fixed lesson binary is missing or cannot start");
        return;
    }
    (void)CloseHandle(write_pipe);
    write_pipe = NULL;

    while (used < C79CRT_LEARNING_CAPTURE_MAX) {
        DWORD chunk = 0U;
        if (!ReadFile(read_pipe, output + used,
                (DWORD)(C79CRT_LEARNING_CAPTURE_MAX - used), &chunk, NULL) || chunk == 0U) {
            break;
        }
        used += chunk;
    }
    output[used] = '\0';
    if (WaitForSingleObject(process.hProcess, C79CRT_LEARNING_TIMEOUT_MS) != WAIT_OBJECT_0) {
        (void)emit(host, "ERROR", "fixed lesson program did not finish in time");
    } else {
        (void)GetExitCodeProcess(process.hProcess, &exit_code);
        if (exit_code == 0U) {
            char *line = output;
            char *next_line;
            (void)emit(host, label, program_name);
            while (line[0] != '\0') {
                next_line = strchr(line, '\n');
                if (next_line != NULL) {
                    *next_line = '\0';
                }
                sanitize_line(line);
                if (line[0] != '\0') {
                    (void)emit(host, label, line);
                }
                if (next_line == NULL) {
                    break;
                }
                line = next_line + 1;
            }
        } else {
            (void)emit(host, "ERROR", "fixed lesson program reported failure");
        }
    }
    (void)CloseHandle(read_pipe);
    (void)CloseHandle(process.hThread);
    (void)CloseHandle(process.hProcess);
}

static void present_screen_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "SCREEN LESSON 1: a Screen is a grid of Cells in memory.");
    (void)emit(host, "GUIDE", "It does not know CRT glow, Windows, Pipe, or C79 Core.");
    emit_excerpt(host, "include/c79crt/screen.h", 16U, 24U);
    emit_excerpt(host, "src/core/screen.c", 19U, 33U);
    (void)emit(host, "GUIDE", "Read index = y * width + x as: row first, then column.");
    run_fixed_program(host, "c79crt-lab-screen.exe", "LAB", NULL);
    run_fixed_program(host, "c79crt_screen_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Predict the index of x=2, y=1 on a 12-column screen.");
}

static void present_opcode_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "OPCODE LESSON 2: queued text must outlive the caller.");
    (void)emit(host, "GUIDE", "The queue stores a value copy, not a borrowed char pointer.");
    emit_excerpt(host, "include/c79crt/opcode.h", 37U, 54U);
    emit_excerpt(host, "src/core/opcode_queue.c", 57U, 79U);
    (void)emit(host, "GUIDE", "After push(), changing the caller object must not change the queued copy.");
    run_fixed_program(host, "c79crt-lab-opcode.exe", "LAB", NULL);
    run_fixed_program(host, "c79crt_opcode_queue_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Explain why queue->items[tail] = *operation is a full value copy.");
}

static void present_runtime_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "RUNTIME LESSON 3: time advances through update(), not a blocking sleep.");
    (void)emit(host, "GUIDE", "TYPE, WAIT, and later work consume elapsed milliseconds in order.");
    emit_excerpt(host, "include/c79crt/runtime.h", 12U, 31U);
    emit_excerpt(host, "src/core/runtime.c", 176U, 193U);
    (void)emit(host, "GUIDE", "At 9ms nothing appears; at 10ms the first typed character appears.");
    run_fixed_program(host, "c79crt-lab-runtime.exe", "LAB", NULL);
    run_fixed_program(host, "c79crt_runtime_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Predict why D appears only after the 50ms WAIT finishes.");
}

static void present_font_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "FONT LESSON 4: a glyph is a small array of pixel bits.");
    (void)emit(host, "GUIDE", "Each byte is one 8-pixel row; the Exidy face expands 8 source rows to 16.");
    emit_excerpt(host, "include/c79crt/font.h", 5U, 18U);
    emit_excerpt(host, "src/font/exidy_font.c", 112U, 128U);
    (void)emit(host, "GUIDE", "Bit 7 is the left pixel. A set bit becomes # in the lab output.");
    run_fixed_program(host, "c79crt-lab-font.exe", "LAB", "A");
    run_fixed_program(host, "c79crt_font_audio_test.exe", "TEST", "assets/audio");
    (void)emit(host, "NEXT", "Look at glyph A: which bits make its two diagonal sides?");
}

static void present_render_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "RENDER LESSON 5: Cells and glyph bits become a clean RGB pixel surface.");
    (void)emit(host, "GUIDE", "This is before scanlines, glow, noise, or phosphor history.");
    emit_excerpt(host, "include/c79crt/render.h", 10U, 18U);
    emit_excerpt(host, "src/render/software_renderer.c", 128U, 146U);
    (void)emit(host, "GUIDE", "Each glyph bit selects foreground or background at x,y in the surface.");
    run_fixed_program(host, "c79crt-lab-render.exe", "LAB", "learning-render.bmp");
    run_fixed_program(host, "c79crt_render_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Open learning-render.bmp: it is a clean frame, not the final CRT effect.");
}

static void present_crt_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "CRT LESSON 6: the compositor owns phosphor history after the Screen is cleared.");
    (void)emit(host, "GUIDE", "It adds persistence, scanlines, vignette, noise, and temporary desync after rendering.");
    emit_excerpt(host, "src/render/crt_compositor.c", 10U, 16U);
    emit_excerpt(host, "src/render/crt_compositor.c", 212U, 239U);
    run_fixed_program(host, "c79crt-lab-crt.exe", "LAB", "learning-crt.bmp");
    run_fixed_program(host, "c79crt_render_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Compare learning-crt.bmp with the clean render frame: only the compositor owns the difference.");
}

static void present_dll_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "DLL LESSON 7: the ABI is a versioned function-table contract, not shared internals.");
    (void)emit(host, "GUIDE", "A host gets an opaque handle, then must destroy it before it unloads the DLL.");
    emit_excerpt(host, "include/c79crt/plugin.h", 62U, 100U);
    emit_excerpt(host, "src/plugin/plugin_entry.c", 226U, 236U);
    run_fixed_program(host, "c79crt-lab-dll.exe", "LAB", "c79crt-plugin.dll");
    run_fixed_program(
        host,
        "c79crt_plugin_load_test.exe",
        "TEST",
        "c79crt-plugin.dll"
    );
    (void)emit(host, "NEXT", "Why does ABI v2 begin with the full ABI v1 table?");
}

static void present_pipe_lesson(C79CRTLearningHost *host)
{
    (void)emit(host, "GUIDE", "PIPE LESSON 8: a message is validated bytes, not an unchecked C struct.");
    (void)emit(host, "GUIDE", "TEXT remains display-only even if its characters look like a command.");
    emit_excerpt(host, "include/c79crt/pipe_v3.h", 48U, 79U);
    emit_excerpt(host, "src/core/pipe_v3_protocol.c", 132U, 166U);
    run_fixed_program(host, "c79crt-lab-pipe.exe", "LAB", NULL);
    run_fixed_program(host, "c79crt_pipe_v3_protocol_test.exe", "TEST", NULL);
    (void)emit(host, "NEXT", "Which three lengths must agree before decode copies text?");
}

static int parse_options(
    int argc,
    char **argv,
    int *out_verify_local,
    C79CRTLessonId *out_lesson
)
{
    int index;
    int verify_local = 0;
    C79CRTLessonId lesson = C79CRT_LESSON_SCREEN;

    if (out_verify_local == NULL || out_lesson == NULL) {
        return 0;
    }
    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--verify-local") == 0) {
            verify_local = 1;
        } else if (strcmp(argv[index], "--lesson") == 0 && index + 1 < argc) {
            ++index;
            if (strcmp(argv[index], "screen") == 0) {
                lesson = C79CRT_LESSON_SCREEN;
            } else if (strcmp(argv[index], "opcode") == 0) {
                lesson = C79CRT_LESSON_OPCODE;
            } else if (strcmp(argv[index], "runtime") == 0) {
                lesson = C79CRT_LESSON_RUNTIME;
            } else if (strcmp(argv[index], "font") == 0) {
                lesson = C79CRT_LESSON_FONT;
            } else if (strcmp(argv[index], "render") == 0) {
                lesson = C79CRT_LESSON_RENDER;
            } else if (strcmp(argv[index], "crt") == 0) {
                lesson = C79CRT_LESSON_CRT;
            } else if (strcmp(argv[index], "dll") == 0) {
                lesson = C79CRT_LESSON_DLL;
            } else if (strcmp(argv[index], "pipe") == 0) {
                lesson = C79CRT_LESSON_PIPE;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }
    *out_verify_local = verify_local;
    *out_lesson = lesson;
    return 1;
}

int main(int argc, char **argv)
{
    C79CRTLearningHost host;
    C79CRTStatus status;
    C79CRTLessonId lesson;
    int verify_local;

    if (!parse_options(argc, argv, &verify_local, &lesson)) {
        (void)fprintf(stderr,
            "Usage: c79crt-learning-host [--verify-local] [--lesson screen|opcode|runtime|font|render|crt|dll|pipe]\n"
        );
        return 2;
    }
    memset(&host, 0, sizeof(host));
    host.verify_local = verify_local;
    if (!verify_local) {
        status = c79crt_pipe_v3_client_connect(NULL, 5000U, &host.client);
        if (status != C79CRT_STATUS_OK) {
            (void)fprintf(stderr, "Open c79-crt first; learning host connect failed: %s\n",
                c79crt_status_string(status));
            return 1;
        }
        if (!consume_capabilities(&host)) {
            c79crt_pipe_v3_client_destroy(host.client);
            return 1;
        }
        (void)emit_snapshot_boundary(&host, C79CRT_V3_SNAPSHOT_BEGIN);
    }
    if (lesson == C79CRT_LESSON_SCREEN) {
        present_screen_lesson(&host);
    } else if (lesson == C79CRT_LESSON_OPCODE) {
        present_opcode_lesson(&host);
    } else if (lesson == C79CRT_LESSON_RUNTIME) {
        present_runtime_lesson(&host);
    } else if (lesson == C79CRT_LESSON_FONT) {
        present_font_lesson(&host);
    } else if (lesson == C79CRT_LESSON_RENDER) {
        present_render_lesson(&host);
    } else if (lesson == C79CRT_LESSON_CRT) {
        present_crt_lesson(&host);
    } else if (lesson == C79CRT_LESSON_DLL) {
        present_dll_lesson(&host);
    } else {
        present_pipe_lesson(&host);
    }
    if (!verify_local) {
        (void)emit_snapshot_boundary(&host, C79CRT_V3_SNAPSHOT_END);
        c79crt_pipe_v3_client_destroy(host.client);
    }
    return host.failed ? 1 : 0;
}
