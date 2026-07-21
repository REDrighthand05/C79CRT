#ifndef C79CRT_RUNTIME_H
#define C79CRT_RUNTIME_H

#include "c79crt/opcode.h"
#include "c79crt/audio.h"
#include "c79crt/screen.h"
#include "c79crt/status.h"

#include <stdint.h>

typedef enum {
    C79CRT_RUNTIME_IDLE = 0,
    C79CRT_RUNTIME_EXECUTING,
    C79CRT_RUNTIME_TYPING,
    C79CRT_RUNTIME_WAITING,
    C79CRT_RUNTIME_INPUT_MODE,
    C79CRT_RUNTIME_ERROR
} C79CRTRuntimeState;

typedef struct C79CRTRuntime C79CRTRuntime;

C79CRTStatus c79crt_runtime_create(
    C79CRTScreen *screen,
    C79CRTOpcodeQueue *queue,
    C79CRTRuntime **out_runtime
);
void c79crt_runtime_destroy(C79CRTRuntime *runtime);
void c79crt_runtime_reset(C79CRTRuntime *runtime);
C79CRTStatus c79crt_runtime_update(
    C79CRTRuntime *runtime,
    uint32_t delta_ms,
    uint64_t now_ms
);
C79CRTRuntimeState c79crt_runtime_state(const C79CRTRuntime *runtime);
int c79crt_runtime_is_idle(const C79CRTRuntime *runtime);
int c79crt_runtime_input_mode(const C79CRTRuntime *runtime);
int c79crt_runtime_take_bell(C79CRTRuntime *runtime);
C79CRTAudioCue c79crt_runtime_take_audio_cue(C79CRTRuntime *runtime);
int c79crt_runtime_take_critical_event(C79CRTRuntime *runtime);
C79CRTStatus c79crt_runtime_last_error(const C79CRTRuntime *runtime);

#endif
