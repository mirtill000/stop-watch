/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "water_picture.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <algorithm>
#include <apps/common/gfx/canvas_pixels.h>
#include <cmath>

namespace {

using aquarium::WaterLine;

constexpr float HalfEdge = 1.7F;
constexpr float Around   = HalfEdge + 0.5F;

template <typename Pixel>
Pixel pixelOf(std::uint32_t color)
{
    return Pixel(static_cast<std::uint8_t>(color >> 16U), static_cast<std::uint8_t>(color >> 8U),
                 static_cast<std::uint8_t>(color));
}

template <typename Pixel>
Pixel blend(const Pixel& under, const Pixel& over, float part)
{
    const auto add = [amount = static_cast<int>(part * 256.0F)](int from, int to) {
        return static_cast<std::uint8_t>(from + (to - from) * amount / 256);
    };
    return Pixel(add(under.R8(), over.R8()), add(under.G8(), over.G8()), add(under.B8(), over.B8()));
}

template <typename Pixel>
void drawPixels(gfx::Canvas& canvas, const WaterLine& line, std::uint32_t water_color, std::uint32_t edge_color)
{
    const gfx::CanvasPixels<Pixel> pixels(canvas);
    // The canvas is as large as the glass. From here on places are those of the world, and steps those of the pixels.
    const float scale   = canvas.scale();
    const float step    = 1.0F / canvas.scale();
    const float middle  = canvas.pixelX(static_cast<float>(canvas.width()) / 2.0F);
    const float center  = canvas.pixelY(static_cast<float>(canvas.height()) / 2.0F);
    const float largest = static_cast<float>(pixels.last_y + 1 - pixels.first) / 2.0F;
    const Pixel water   = pixelOf<Pixel>(water_color);
    const Pixel edge    = pixelOf<Pixel>(edge_color);
    const float low     = line.lowest - 2.0F * Around;
    const float high    = line.highest + 2.0F * Around;
    for (int row = pixels.first; row <= pixels.last_y; ++row) {
        const float down = static_cast<float>(row) - center;
        // The corners are not seen.
        const auto beside = std::sqrt(std::max(0.0F, largest * largest - down * down));
        const int start   = std::max(pixels.first, static_cast<int>(middle - beside) - 1);
        const int end     = std::min(pixels.last_x, static_cast<int>(middle + beside) + 1);
        const float left  = static_cast<float>(start) - middle;
        auto* const pixel = pixels.row(row) + start;
        // Of the first pixel. The next ones follow along the row.
        const float x        = (left * line.cosine + down * line.sine) * step;
        const float y        = (left * line.sine - down * line.cosine) * step;
        const float along_x  = line.cosine * step;
        const float along_y  = line.sine * step;
        for (int column = 0; column <= end - start; ++column) {
            const float place_y = y + static_cast<float>(column) * along_y;
            if (place_y >= high) {
                continue;
            }
            if (place_y <= low) {
                pixel[column] = water;
                continue;
            }
            const float place_x = std::clamp((x + static_cast<float>(column) * along_x + WaterLine::Reach) / 2.0F,
                                             0.0F, static_cast<float>(WaterLine::Count) - 1.001F);
            const auto index    = static_cast<std::size_t>(place_x);
            const float first   = line.heights[index];
            const float slope   = line.heights[index + 1] - first;
            // From the line, not only up and down.
            const float away = (place_y - first - slope * (place_x - static_cast<float>(index))) *
                               (1.0F - std::min(0.4F, 0.125F * slope * slope));
            if (away >= Around) {
                continue;
            }
            if (away <= -Around) {
                pixel[column] = water;
                continue;
            }
            const float inside = std::clamp(0.5F - away * scale, 0.0F, 1.0F);
            const float bright = std::clamp((HalfEdge - std::abs(away)) * scale + 0.5F, 0.0F, 1.0F);
            pixel[column]      = blend(blend(pixel[column], water, inside), edge, bright);
        }
    }
}

}  // namespace

namespace aquarium {

void drawWater(gfx::Canvas& canvas, const WaterLine& line, std::uint32_t water, std::uint32_t edge)
{
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        drawPixels<lgfx::rgb565_t>(canvas, line, water, edge);
    } else {
        drawPixels<lgfx::swap565_t>(canvas, line, water, edge);
    }
}

}  // namespace aquarium
