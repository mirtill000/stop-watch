/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "image.h"

#include "image_reader.h"

#include <algorithm>
#include <cmath>

namespace gfx {

namespace {

// Of the pictures that were drawn to be on a tile of the menu.
constexpr std::uint32_t IconBackground = 0xF4F4F5;

lgfx::swap565_t swapped(std::uint32_t color)
{
    return lgfx::swap565_t(static_cast<std::uint8_t>(color >> 16U), static_cast<std::uint8_t>(color >> 8U),
                           static_cast<std::uint8_t>(color));
}

void drawOver(gfx::Canvas& canvas, const gfx_image_dsc_t& picture, int x, int y, std::uint32_t background)
{
    const bool sharp  = canvas.isDense() && picture.sharp != nullptr;
    const auto& image = sharp ? *picture.sharp : picture;
    std::array<std::uint16_t, 240> row;
    if (image.width > row.size()) {
        return;
    }
    // The middle stays in its place.
    const auto start = [&canvas](float place, int size, int pixels) {
        const float space = static_cast<float>(size) * canvas.scale() - static_cast<float>(pixels);
        return static_cast<int>(std::lround(place + space / 2.0F));
    };
    const int left = start(canvas.pixelX(static_cast<float>(x)), picture.width, image.width);
    const int top  = start(canvas.pixelY(static_cast<float>(y)), picture.height, image.height);
    const IconPalette palette(image, background);
    ImageReader reader(image, palette.colors());
    for (int line = 0; line < image.height && reader.read(row.data(), image.width); ++line) {
        replaceIconBackground(row.data(), image.width, background);
        const auto* pixels = reinterpret_cast<const lgfx::swap565_t*>(row.data());
        if (sharp) {
            canvas.pixels().pushImage(left, top + line, image.width, 1, pixels);
        } else {
            canvas.pushImage(x, y + line, image.width, 1, pixels);
        }
    }
}

}  // namespace

IconPalette::IconPalette(const gfx_image_dsc_t& image, std::uint32_t background) : _used(image.opacity != nullptr)
{
    if (!_used) {
        return;
    }
    const auto mixed = [](std::uint32_t under, std::uint32_t over, std::uint32_t opacity) {
        return static_cast<std::uint8_t>((under * (255U - opacity) + over * opacity + 127U) / 255U);
    };
    const auto* from        = reinterpret_cast<const lgfx::swap565_t*>(image.palette);
    const std::size_t count = std::min<std::size_t>(image.stride, _colors.size());
    for (std::size_t index = 0; index < count; ++index) {
        const std::uint32_t opacity = image.opacity[index];
        _colors[index]              = lgfx::swap565_t(mixed(background >> 16U & 0xFFU, from[index].R8(), opacity),
                                                      mixed(background >> 8U & 0xFFU, from[index].G8(), opacity),
                                                      mixed(background & 0xFFU, from[index].B8(), opacity))
                             .raw;
    }
}

void drawImage(gfx::Canvas& canvas, const gfx_image_dsc_t& image, int x, int y)
{
    drawOver(canvas, image, x, y, canvas.tint(IconBackground));
}

void drawIcon(gfx::Canvas& canvas, const gfx_image_dsc_t& image, int x, int y, std::uint32_t background)
{
    drawOver(canvas, image, x, y, canvas.tint(background));
}

void replaceIconBackground(std::uint16_t* pixels, std::size_t count, std::uint32_t background)
{
    const std::uint16_t from = swapped(IconBackground).raw;
    const std::uint16_t to   = swapped(background).raw;
    if (from != to) {
        std::replace(pixels, pixels + count, from, to);
    }
}

}  // namespace gfx
