#include "c79crt/render.h"

#include <stdio.h>

static int write_u16(FILE *file, uint16_t value)
{
    unsigned char bytes[2];
    bytes[0] = (unsigned char)(value & 0xFFU);
    bytes[1] = (unsigned char)((value >> 8U) & 0xFFU);
    return fwrite(bytes, 1U, sizeof(bytes), file) == sizeof(bytes);
}

static int write_u32(FILE *file, uint32_t value)
{
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(value & 0xFFU);
    bytes[1] = (unsigned char)((value >> 8U) & 0xFFU);
    bytes[2] = (unsigned char)((value >> 16U) & 0xFFU);
    bytes[3] = (unsigned char)((value >> 24U) & 0xFFU);
    return fwrite(bytes, 1U, sizeof(bytes), file) == sizeof(bytes);
}

C79CRTStatus c79crt_surface_write_bmp(
    const C79CRTSurface *surface,
    const char *path
)
{
    FILE *file;
    size_t y;
    uint32_t image_size;
    uint32_t file_size;

    if (surface == NULL || surface->pixels == NULL || path == NULL ||
        surface->width > 0x7FFFFFFFU || surface->height > 0x7FFFFFFFU ||
        surface->width * surface->height > UINT32_MAX / 4U) {
        return C79CRT_STATUS_INVALID_ARGUMENT;
    }
    image_size = (uint32_t)(surface->width * surface->height * 4U);
    file_size = 14U + 40U + image_size;
    file = fopen(path, "wb");
    if (file == NULL) {
        return C79CRT_STATUS_RENDER_FAILURE;
    }

    if (!write_u16(file, 0x4D42U) ||
        !write_u32(file, file_size) ||
        !write_u16(file, 0U) ||
        !write_u16(file, 0U) ||
        !write_u32(file, 54U) ||
        !write_u32(file, 40U) ||
        !write_u32(file, (uint32_t)surface->width) ||
        !write_u32(file, (uint32_t)surface->height) ||
        !write_u16(file, 1U) ||
        !write_u16(file, 32U) ||
        !write_u32(file, 0U) ||
        !write_u32(file, image_size) ||
        !write_u32(file, 2835U) ||
        !write_u32(file, 2835U) ||
        !write_u32(file, 0U) ||
        !write_u32(file, 0U)) {
        (void)fclose(file);
        return C79CRT_STATUS_RENDER_FAILURE;
    }

    for (y = surface->height; y > 0U; --y) {
        if (fwrite(
                surface->pixels + (y - 1U) * surface->width,
                sizeof(uint32_t),
                surface->width,
                file
            ) != surface->width) {
            (void)fclose(file);
            return C79CRT_STATUS_RENDER_FAILURE;
        }
    }
    if (fclose(file) != 0) {
        return C79CRT_STATUS_RENDER_FAILURE;
    }
    return C79CRT_STATUS_OK;
}
