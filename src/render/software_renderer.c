#include "c79crt/render.h"

#include "c79crt/font.h"

#include <stdint.h>
#include <stdlib.h>

struct C79CRTRenderer {
    const C79CRTProfile *profile;
    C79CRTSurface surface;
};

static uint32_t brighten(uint32_t color)
{
    uint32_t red = (color >> 16U) & 0xFFU;
    uint32_t green = (color >> 8U) & 0xFFU;
    uint32_t blue = color & 0xFFU;
    red = red + (255U - red) / 4U;
    green = green + (255U - green) / 4U;
    blue = blue + (255U - blue) / 4U;
    return (red << 16U) | (green << 8U) | blue;
}

C79CRTStatus c79crt_surface_create(
    size_t width,
    size_t height,
    C79CRTSurface *out_surface
)
{
    size_t count;

    if (out_surface == NULL || width == 0U || height == 0U ||
        height > SIZE_MAX / width) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    out_surface->width = 0U;
    out_surface->height = 0U;
    out_surface->pixels = NULL;
    count = width * height;
    if (count > SIZE_MAX / sizeof(uint32_t)) {
        return C79CRT_STATUS_INVALID_DIMENSIONS;
    }
    out_surface->pixels = (uint32_t *)calloc(count, sizeof(uint32_t));
    if (out_surface->pixels == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    out_surface->width = width;
    out_surface->height = height;
    return C79CRT_STATUS_OK;
}

void c79crt_surface_destroy(C79CRTSurface *surface)
{
    if (surface != NULL) {
        free(surface->pixels);
        surface->pixels = NULL;
        surface->width = 0U;
        surface->height = 0U;
    }
}

void c79crt_surface_clear(C79CRTSurface *surface, uint32_t rgb)
{
    size_t index;
    size_t count;
    if (surface == NULL || surface->pixels == NULL) {
        return;
    }
    count = surface->width * surface->height;
    for (index = 0U; index < count; ++index) {
        surface->pixels[index] = rgb;
    }
}

C79CRTStatus c79crt_renderer_create(
    const C79CRTProfile *profile,
    C79CRTRenderer **out_renderer
)
{
    C79CRTRenderer *renderer;
    C79CRTStatus status;

    if (out_renderer == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    *out_renderer = NULL;
    status = c79crt_profile_validate(profile);
    if (status != C79CRT_STATUS_OK) {
        return status;
    }
    renderer = (C79CRTRenderer *)calloc(1U, sizeof(*renderer));
    if (renderer == NULL) {
        return C79CRT_STATUS_OUT_OF_MEMORY;
    }
    renderer->profile = profile;
    status = c79crt_surface_create(
        profile->logical_width,
        profile->logical_height,
        &renderer->surface
    );
    if (status != C79CRT_STATUS_OK) {
        free(renderer);
        return status;
    }
    *out_renderer = renderer;
    return C79CRT_STATUS_OK;
}

void c79crt_renderer_destroy(C79CRTRenderer *renderer)
{
    if (renderer != NULL) {
        c79crt_surface_destroy(&renderer->surface);
        free(renderer);
    }
}

C79CRTStatus c79crt_renderer_render(
    C79CRTRenderer *renderer,
    const C79CRTScreen *screen,
    int cursor_visible
)
{
    size_t cell_x;
    size_t cell_y;
    uint8_t glyph[16];
    C79CRTCell cell;

    if (renderer == NULL || screen == NULL ||
        c79crt_screen_width(screen) != renderer->profile->columns ||
        c79crt_screen_height(screen) != renderer->profile->rows) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }

    c79crt_surface_clear(
        &renderer->surface,
        renderer->profile->palette[C79CRT_COLOR_BACKGROUND]
    );

    for (cell_y = 0U; cell_y < renderer->profile->rows; ++cell_y) {
        for (cell_x = 0U; cell_x < renderer->profile->columns; ++cell_x) {
            size_t pixel_y;
            uint32_t foreground;
            uint32_t background;
            int inverse;

            (void)c79crt_screen_read_at(screen, cell_x, cell_y, &cell);
            foreground = renderer->profile->palette[
                cell.foreground < C79CRT_PALETTE_SIZE ?
                    cell.foreground : C79CRT_COLOR_DEFAULT_TEXT
            ];
            background = renderer->profile->palette[
                cell.background < C79CRT_PALETTE_SIZE ?
                    cell.background : C79CRT_COLOR_BACKGROUND
            ];
            inverse = (cell.flags & C79CRT_CELL_INVERSE) != 0U;
            if (inverse) {
                uint32_t swap = foreground;
                foreground = background;
                background = swap;
            }
            if ((cell.flags & C79CRT_CELL_BRIGHT) != 0U) {
                foreground = brighten(foreground);
            }
            c79crt_font_glyph(
                renderer->profile->font_id, cell.character, glyph
            );

            for (pixel_y = 0U;
                 pixel_y < renderer->profile->glyph_height;
                 ++pixel_y) {
                size_t pixel_x;
                size_t y = cell_y * renderer->profile->glyph_height + pixel_y;
                for (pixel_x = 0U;
                     pixel_x < renderer->profile->glyph_width;
                     ++pixel_x) {
                    size_t x = cell_x * renderer->profile->glyph_width + pixel_x;
                    uint8_t mask = (uint8_t)(0x80U >> pixel_x);
                    renderer->surface.pixels[
                        y * renderer->surface.width + x
                    ] = (glyph[pixel_y] & mask) != 0U ?
                        foreground : background;
                }
            }
        }
    }

    if (cursor_visible) {
        size_t cursor_x = c79crt_screen_cursor_x(screen);
        size_t cursor_y = c79crt_screen_cursor_y(screen);
        size_t y = cursor_y * renderer->profile->glyph_height +
            renderer->profile->glyph_height - 2U;
        size_t start_x = cursor_x * renderer->profile->glyph_width;
        size_t x;
        uint32_t color = renderer->profile->palette[C79CRT_COLOR_CURSOR];
        for (x = start_x;
             x < start_x + renderer->profile->glyph_width;
             ++x) {
            renderer->surface.pixels[y * renderer->surface.width + x] = color;
            renderer->surface.pixels[
                (y + 1U) * renderer->surface.width + x
            ] = color;
        }
    }
    return C79CRT_STATUS_OK;
}

const C79CRTSurface *c79crt_renderer_surface(
    const C79CRTRenderer *renderer
)
{
    return renderer != NULL ? &renderer->surface : NULL;
}
