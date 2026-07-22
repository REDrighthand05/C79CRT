#include <limits.h>
#include <stdint.h>
#include <stdio.h>

/* Every installed public header must remain self-contained in C11. */
#include "c79crt/adapter.h"
#include "c79crt/app.h"
#include "c79crt/audio.h"
#include "c79crt/boot_scene.h"
#include "c79crt/crt.h"
#include "c79crt/device.h"
#include "c79crt/device_types.h"
#include "c79crt/display.h"
#include "c79crt/font.h"
#include "c79crt/input.h"
#include "c79crt/opcode.h"
#include "c79crt/pipe.h"
#include "c79crt/pipe_client.h"
#include "c79crt/pipe_v3.h"
#include "c79crt/pipe_v3_client.h"
#include "c79crt/plugin.h"
#include "c79crt/profile.h"
#include "c79crt/reference_session.h"
#include "c79crt/render.h"
#include "c79crt/runtime.h"
#include "c79crt/screen.h"
#include "c79crt/status.h"

#if !defined(__STDC_VERSION__) || (__STDC_VERSION__ < 201112L)
#error "C79CRT requires a conforming C11 compiler."
#endif

_Static_assert(CHAR_BIT == 8, "C79CRT requires 8-bit bytes.");
_Static_assert(sizeof(uint8_t) == 1U, "uint8_t must occupy one byte.");
_Static_assert(sizeof(uint32_t) == 4U, "uint32_t must occupy four bytes.");

int main(void)
{
    (void)puts("PASS: C11 environment contract");
    return 0;
}
