#ifndef C79CRT_CRT_H
#define C79CRT_CRT_H

#include "c79crt/profile.h"
#include "c79crt/render.h"
#include "c79crt/status.h"

#include <stdint.h>

typedef struct C79CRTCompositor C79CRTCompositor;

C79CRTStatus c79crt_compositor_create(
    const C79CRTProfile *profile,
    C79CRTCompositor **out_compositor
);
void c79crt_compositor_destroy(C79CRTCompositor *compositor);
void c79crt_compositor_reset(
    C79CRTCompositor *compositor,
    uint32_t random_seed
);
void c79crt_compositor_trigger_desync(
    C79CRTCompositor *compositor,
    uint32_t duration_ms
);
C79CRTStatus c79crt_compositor_compose(
    C79CRTCompositor *compositor,
    const C79CRTSurface *clean,
    uint32_t delta_ms
);
const C79CRTSurface *c79crt_compositor_surface(
    const C79CRTCompositor *compositor
);

#endif
