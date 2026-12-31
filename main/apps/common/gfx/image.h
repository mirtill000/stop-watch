/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <assets/gfx_image.h>
#include <array>
#include <cstddef>
#include <cstdint>

namespace gfx {

// Up to 240 pixels wide. Parts out of the canvas are cut.
void drawImage(gfx::Canvas& canvas, const gfx_image_dsc_t& image, int x, int y);

// An icon of the menu, whose background takes another color.
void drawIcon(gfx::Canvas& canvas, const gfx_image_dsc_t& image, int x, int y, std::uint32_t background);

// The colors of a picture that was cut out of its background, on another one: for an ImageReader.
class IconPalette {
public:
    IconPalette(const gfx_image_dsc_t& image, std::uint32_t background);
    // Nothing when the picture has its own background.
    const std::uint16_t* colors() const
    {
        return _used ? _colors.data() : nullptr;
    }

private:
    std::array<std::uint16_t, 256> _colors{};
    const bool _used;
};

// The change of an icon with its own background, in a row of pixels.
void replaceIconBackground(std::uint16_t* pixels, std::size_t count, std::uint32_t background);

}  // namespace gfx
