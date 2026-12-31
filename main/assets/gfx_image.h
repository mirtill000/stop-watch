/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    GFX_IMAGE_FORMAT_RGB565_SWAPPED = 0,
    // Runs of bytes, each an index of the palette. A count from 0 to 127 is followed by one more index than that, a
    // count from 128 by one index repeated count - 126 times.
    GFX_IMAGE_FORMAT_INDEXED_RUNS,
} gfx_image_format_t;

typedef struct gfx_image_dsc {
    const void* data;
    uint32_t data_size;
    uint16_t width;
    uint16_t height;
    // Of a row, in bytes. With an opacity, how many colors there are.
    uint16_t stride;
    gfx_image_format_t format;
    // RGB565, swapped. Only for the indexed format.
    const uint16_t* palette;
    // How much each color of the palette covers what is behind the picture, or nothing when all of them do.
    const uint8_t* opacity;
    // The same picture for the canvas with the pixels of the panel, or nothing.
    const struct gfx_image_dsc* sharp;
} gfx_image_dsc_t;

#ifdef __cplusplus
}
#endif
