#include "c79crt/audio.h"

const char *c79crt_audio_cue_name(C79CRTAudioCue cue)
{
    switch (cue) {
        case C79CRT_AUDIO_NONE: return "none";
        case C79CRT_AUDIO_CONTACT: return "contact";
        case C79CRT_AUDIO_CHECKING: return "checking";
        case C79CRT_AUDIO_CONFIRM: return "confirm";
        case C79CRT_AUDIO_WARNING: return "warning";
        case C79CRT_AUDIO_FAULT: return "fault";
        case C79CRT_AUDIO_CRT_SYNC: return "crt_sync";
        default: return "invalid";
    }
}
