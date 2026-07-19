#ifndef C79CRT_RENDER_H
#define C79CRT_RENDER_H

#include "c79crt/profile.h"
#include "c79crt/screen.h"
#include "c79crt/status.h"

#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t width;
    size_t height;
    uint32_t *pixels;
} C79CRTSurface;

typedef struct C79CRTRenderer C79CRTRenderer;

C79CRTStatus c79crt_surface_create(
    size_t width,
    size_t height,
    C79CRTSurface *out_surface
);
void c79crt_surface_destroy(C79CRTSurface *surface);
void c79crt_surface_clear(C79CRTSurface *surface, uint32_t rgb);

C79CRTStatus c79crt_renderer_create(
    const C79CRTProfile *profile,
    C79CRTRenderer **out_renderer
);
void c79crt_renderer_destroy(C79CRTRenderer *renderer);
C79CRTStatus c79crt_renderer_render(
    C79CRTRenderer *renderer,
    const C79CRTScreen *screen,
    int cursor_visible
);
const C79CRTSurface *c79crt_renderer_surface(
    const C79CRTRenderer *renderer
);

C79CRTStatus c79crt_surface_write_bmp(
    const C79CRTSurface *surface,
    const char *path
);

#endif
