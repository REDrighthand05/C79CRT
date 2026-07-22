#ifndef C79CRT_BOOT_SCENE_INTERNAL_H
#define C79CRT_BOOT_SCENE_INTERNAL_H

#include "c79crt/boot_scene.h"

C79CRTStatus c79crt_exidy_boot_scene_enqueue_c79(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
);
C79CRTStatus c79crt_exidy_boot_scene_enqueue_reference(
    C79CRTDisplay *display,
    const C79CRTBootReport *report
);

#endif
