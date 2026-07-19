#include "c79crt/profile.h"

static const C79CRTProfile exidy_profile = {
    "exidy",
    "C79 Exidy-inspired CRT",
    80U, 25U,
    8U, 16U,
    640U, 400U,
    1280U, 800U,
    10U, 2U,
    12U, 48U,
    {
        0x00060808U,
        0x00C8D2CEU,
        0x006D7774U,
        0x004FAE62U,
        0x00C19B4AU,
        0x00B94B4BU,
        0x00F05A5AU,
        0x00D7E1DDU,
        0x009BC7AEU
    },
    24U, 16U, 90U, 300U,
    222U, 34U, 6U, 90U, 24U,
    C79CRT_FONT_EXIDY
};

static const C79CRTProfile clean_profile = {
    "clean",
    "C79 clean diagnostic",
    80U, 25U,
    8U, 16U,
    640U, 400U,
    1280U, 800U,
    4U, 2U,
    4U, 52U,
    {
        0x00000000U,
        0x00E8EEE8U,
        0x00808880U,
        0x005FCF71U,
        0x00D8B052U,
        0x00D95454U,
        0x00FF6262U,
        0x00FFFFFFU,
        0x00FFFFFFU
    },
    10U, 8U, 30U, 100U,
    180U, 0U, 0U, 0U, 0U,
    C79CRT_FONT_DEFAULT
};

const C79CRTProfile *c79crt_profile_exidy(void)
{
    return &exidy_profile;
}

const C79CRTProfile *c79crt_profile_clean(void)
{
    return &clean_profile;
}

C79CRTStatus c79crt_profile_validate(const C79CRTProfile *profile)
{
    if (profile == NULL || profile->id == NULL || profile->name == NULL) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    if (profile->columns == 0U || profile->rows == 0U ||
        profile->glyph_width != 8U || profile->glyph_height != 16U) {
        return C79CRT_STATUS_PROFILE_FAILURE;
    }
    if (profile->logical_width != profile->columns * profile->glyph_width ||
        profile->logical_height != profile->rows * profile->glyph_height) {
        return C79CRT_STATUS_PROFILE_FAILURE;
    }
    if (profile->boot_origin_x >= profile->columns ||
        profile->boot_origin_y >= profile->rows ||
        profile->body_column >= profile->columns ||
        profile->status_column >= profile->columns) {
        return C79CRT_STATUS_PROFILE_FAILURE;
    }
    return C79CRT_STATUS_OK;
}
