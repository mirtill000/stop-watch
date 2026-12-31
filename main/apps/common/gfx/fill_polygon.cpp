/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "fill_polygon.h"

#include "canvas_pixels.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace gfx {

namespace {

template <typename Pixel>
void fillPixels(gfx::Canvas& canvas, const Polygon& polygon, std::uint32_t color)
{
    if (polygon.size() < 3) {
        return;
    }
    float left   = polygon[0].x;
    float right  = left;
    float top    = polygon[0].y;
    float bottom = top;
    for (std::size_t index = 1; index < polygon.size(); ++index) {
        left   = std::min(left, polygon[index].x);
        right  = std::max(right, polygon[index].x);
        top    = std::min(top, polygon[index].y);
        bottom = std::max(bottom, polygon[index].y);
    }
    const CanvasPixels<Pixel> pixels(canvas);
    std::array<std::uint8_t, round_screen::PanelSize> cover;
    const int first = std::max(pixels.first, static_cast<int>(std::floor(left)));
    const int last  = std::min(pixels.last_x, static_cast<int>(std::floor(right)));
    if (first > last || last - pixels.first >= static_cast<int>(cover.size())) {
        return;
    }
    const int red   = static_cast<int>((color >> 16) & 0xFFU);
    const int green = static_cast<int>((color >> 8) & 0xFFU);
    const int blue  = static_cast<int>(color & 0xFFU);
    const int end   = std::min(pixels.last_y, static_cast<int>(std::floor(bottom)));
    for (int y = std::max(pixels.first, static_cast<int>(std::floor(top))); y <= end; ++y) {
        if (!gfx::coverRow(polygon, y, cover.data(), last - pixels.first + 1, pixels.first)) {
            continue;
        }
        auto* const row = pixels.row(y);
        for (int x = first; x <= last; ++x) {
            const int part = cover[static_cast<std::size_t>(x - pixels.first)];
            if (part == 0) {
                continue;
            }
            auto& pixel    = row[x];
            const auto add = [part](int under, int over) {
                return static_cast<std::uint8_t>(under + (over - under) * part / 255);
            };
            pixel = part >= 252 ? Pixel(static_cast<std::uint8_t>(red), static_cast<std::uint8_t>(green),
                                        static_cast<std::uint8_t>(blue))
                                : Pixel(add(pixel.R8(), red), add(pixel.G8(), green), add(pixel.B8(), blue));
        }
    }
}

}  // namespace

void fillPolygon(gfx::Canvas& canvas, const Polygon& shape, std::uint32_t color)
{
    color = canvas.tint(color);
    Polygon scaled;
    if (canvas.isDense()) {
        for (std::size_t index = 0; index < shape.size(); ++index) {
            scaled.add({canvas.pixelX(shape[index].x), canvas.pixelY(shape[index].y)});
        }
    }
    const auto& polygon = canvas.isDense() ? scaled : shape;
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        fillPixels<lgfx::rgb565_t>(canvas, polygon, color);
    } else {
        fillPixels<lgfx::swap565_t>(canvas, polygon, color);
    }
}

}  // namespace gfx
