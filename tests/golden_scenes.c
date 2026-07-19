#include "golden_scenes.h"

#include "c79crt/profile.h"
#include "c79crt/render.h"
#include "c79crt/screen.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    GOLDEN_EMPTY = 0,
    GOLDEN_BOOT,
    GOLDEN_SUCCESS,
    GOLDEN_ERROR,
    GOLDEN_INPUT,
    GOLDEN_SCROLL,
    GOLDEN_COUNT
};

static const char *const golden_names[GOLDEN_COUNT] = {
    "empty.bmp",
    "boot.bmp",
    "success.bmp",
    "error.bmp",
    "input.bmp",
    "scroll.bmp"
};

static C79CRTStatus set_style(
    C79CRTScreen *screen,
    C79CRTColor color,
    uint8_t flags
)
{
    return c79crt_screen_set_style(
        screen, color, C79CRT_COLOR_BACKGROUND, flags
    );
}

static C79CRTStatus write_line(
    C79CRTScreen *screen,
    size_t x,
    size_t y,
    C79CRTColor color,
    const char *text,
    uint64_t now_ms
)
{
    C79CRTStatus status = c79crt_screen_set_cursor(screen, x, y);
    if (status == C79CRT_STATUS_OK) {
        status = set_style(screen, color, C79CRT_CELL_BRIGHT);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_screen_write(screen, text, now_ms);
    }
    return status;
}

static C79CRTStatus populate_scene(
    int scene,
    C79CRTScreen *screen,
    int *out_cursor
)
{
    C79CRTStatus status = c79crt_screen_clear(
        screen,
        C79CRT_COLOR_DEFAULT_TEXT,
        C79CRT_COLOR_BACKGROUND,
        0U
    );
    *out_cursor = 0;
    if (status != C79CRT_STATUS_OK || scene == GOLDEN_EMPTY) {
        return status;
    }
    if (scene == GOLDEN_BOOT) {
        status = write_line(
            screen, 10U, 2U, C79CRT_COLOR_DEFAULT_TEXT,
            "system startup", 10U
        );
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 10U, 4U, C79CRT_COLOR_DEFAULT_TEXT,
                "C79 BIOS", 20U
            );
        }
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 10U, 5U, C79CRT_COLOR_DEFAULT_TEXT,
                "VERSION 1.0", 30U
            );
        }
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 10U, 8U, C79CRT_COLOR_SUCCESS,
                "BEGIN MEMORY BOARD                    [ OK ]", 40U
            );
        }
    } else if (scene == GOLDEN_SUCCESS) {
        status = write_line(
            screen, 10U, 6U, C79CRT_COLOR_DEFAULT_TEXT,
            "MODULE LOAD COMPLETE", 10U
        );
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 48U, 6U, C79CRT_COLOR_SUCCESS,
                "[ OK ]", 20U
            );
        }
    } else if (scene == GOLDEN_ERROR) {
        status = write_line(
            screen, 10U, 6U, C79CRT_COLOR_DEFAULT_TEXT,
            "DISPLAY LINK FAILURE", 10U
        );
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 48U, 6U, C79CRT_COLOR_CRITICAL,
                "[ FAIL ]", 20U
            );
        }
    } else if (scene == GOLDEN_INPUT) {
        status = write_line(
            screen, 10U, 20U, C79CRT_COLOR_SUCCESS,
            "Ready to receive.", 10U
        );
        if (status == C79CRT_STATUS_OK) {
            status = write_line(
                screen, 10U, 22U, C79CRT_COLOR_INPUT,
                "> status", 20U
            );
        }
        *out_cursor = 1;
    } else if (scene == GOLDEN_SCROLL) {
        unsigned int row;
        for (row = 0U; row < 30U && status == C79CRT_STATUS_OK; ++row) {
            char line[32];
            int written = snprintf(
                line, sizeof(line), "RUNTIME TRACE ROW %02u", row
            );
            if (written < 0 || (size_t)written >= sizeof(line)) {
                status = C79CRT_STATUS_INTERNAL_INVARIANT;
                break;
            }
            status = set_style(
                screen,
                row == 29U ?
                    C79CRT_COLOR_SUCCESS : C79CRT_COLOR_DIM_TEXT,
                0U
            );
            if (status == C79CRT_STATUS_OK) {
                status = c79crt_screen_write(screen, line, row + 1U);
            }
            if (status == C79CRT_STATUS_OK) {
                status = c79crt_screen_newline(screen, row + 1U);
            }
        }
    } else {
        status = C79CRT_STATUS_INVALID_ARGUMENT;
    }
    return status;
}

static int build_scene(
    int scene,
    C79CRTScreen **out_screen,
    C79CRTRenderer **out_renderer
)
{
    const C79CRTProfile *profile = c79crt_profile_exidy();
    C79CRTScreen *screen = NULL;
    C79CRTRenderer *renderer = NULL;
    C79CRTStatus status = c79crt_screen_create(
        profile->columns, profile->rows, &screen
    );
    int cursor = 0;

    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_create(profile, &renderer);
    }
    if (status == C79CRT_STATUS_OK) {
        status = populate_scene(scene, screen, &cursor);
    }
    if (status == C79CRT_STATUS_OK) {
        status = c79crt_renderer_render(renderer, screen, cursor);
    }
    if (status != C79CRT_STATUS_OK) {
        c79crt_renderer_destroy(renderer);
        c79crt_screen_destroy(screen);
        return 0;
    }
    *out_screen = screen;
    *out_renderer = renderer;
    return 1;
}

static int make_path(
    char *output,
    size_t capacity,
    const char *directory,
    const char *name
)
{
    int written = snprintf(
        output, capacity, "%s\\%s", directory, name
    );
    return written >= 0 && (size_t)written < capacity;
}

int c79crt_golden_write_all(const char *directory)
{
    int scene;
    for (scene = 0; scene < GOLDEN_COUNT; ++scene) {
        C79CRTScreen *screen = NULL;
        C79CRTRenderer *renderer = NULL;
        char path[512];
        C79CRTStatus status;
        if (!build_scene(scene, &screen, &renderer) ||
            !make_path(
                path, sizeof(path), directory, golden_names[scene]
            )) {
            c79crt_renderer_destroy(renderer);
            c79crt_screen_destroy(screen);
            return 0;
        }
        status = c79crt_surface_write_bmp(
            c79crt_renderer_surface(renderer), path
        );
        c79crt_renderer_destroy(renderer);
        c79crt_screen_destroy(screen);
        if (status != C79CRT_STATUS_OK) {
            return 0;
        }
    }
    return 1;
}

static int read_u32(FILE *file, uint32_t *out_value)
{
    unsigned char bytes[4];
    if (fread(bytes, 1U, sizeof(bytes), file) != sizeof(bytes)) {
        return 0;
    }
    *out_value = (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8U) |
        ((uint32_t)bytes[2] << 16U) |
        ((uint32_t)bytes[3] << 24U);
    return 1;
}

static int compare_surface_to_bmp(
    const C79CRTSurface *surface,
    const char *path
)
{
    FILE *file = fopen(path, "rb");
    unsigned char prefix[18];
    uint32_t width;
    uint32_t height;
    size_t y;
    int equal = 1;
    if (file == NULL ||
        fread(prefix, 1U, sizeof(prefix), file) != sizeof(prefix) ||
        prefix[0] != 'B' || prefix[1] != 'M' ||
        fseek(file, 18L, SEEK_SET) != 0 ||
        !read_u32(file, &width) || !read_u32(file, &height) ||
        width != surface->width || height != surface->height ||
        fseek(file, 54L, SEEK_SET) != 0) {
        if (file != NULL) {
            (void)fclose(file);
        }
        return 0;
    }
    for (y = surface->height; y > 0U && equal; --y) {
        size_t x;
        for (x = 0U; x < surface->width; ++x) {
            uint32_t pixel;
            if (!read_u32(file, &pixel) ||
                pixel != surface->pixels[(y - 1U) * surface->width + x]) {
                equal = 0;
                break;
            }
        }
    }
    if (fgetc(file) != EOF) {
        equal = 0;
    }
    (void)fclose(file);
    return equal;
}

int c79crt_golden_verify_all(const char *directory)
{
    int scene;
    for (scene = 0; scene < GOLDEN_COUNT; ++scene) {
        C79CRTScreen *screen = NULL;
        C79CRTRenderer *renderer = NULL;
        char path[512];
        int equal;
        if (!build_scene(scene, &screen, &renderer) ||
            !make_path(
                path, sizeof(path), directory, golden_names[scene]
            )) {
            c79crt_renderer_destroy(renderer);
            c79crt_screen_destroy(screen);
            return 0;
        }
        equal = compare_surface_to_bmp(
            c79crt_renderer_surface(renderer), path
        );
        c79crt_renderer_destroy(renderer);
        c79crt_screen_destroy(screen);
        if (!equal) {
            (void)fprintf(stderr, "golden mismatch: %s\n", path);
            return 0;
        }
    }
    return 1;
}
