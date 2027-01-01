/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "ring.h"

#include "canvas_pixels.h"
#include "sector.h"

#include <M5GFX.h>
#include <algorithm>
#include <cmath>

namespace gfx {

namespace {

template <typename Pixel>
void fill(gfx::Canvas& canvas, const Ring& ring, float amount, std::uint32_t color)
{
    constexpr float Turn = 2.0F * 3.14159265F;
    const CanvasPixels<Pixel> pixels(canvas);
    const float scale  = canvas.scale();
    const float x      = canvas.pixelX(ring.x);
    const float y      = canvas.pixelY(ring.y);
    const float radius = ring.radius * scale;
    const float half   = ring.width * scale / 2.0F;
    const float outer  = radius + half + 1.0F;
    const float inner  = std::max(0.0F, radius - half - 1.0F);
    const bool whole   = amount >= 1.0F;
    // Of the end, from the middle.
    const float end_x = std::sin(amount * Turn);
    const float end_y = -std::cos(amount * Turn);
    const int red     = static_cast<int>(color >> 16U & 0xFFU);
    const int green   = static_cast<int>(color >> 8U & 0xFFU);
    const int blue    = static_cast<int>(color & 0xFFU);
    const Pixel solid(static_cast<std::uint8_t>(red), static_cast<std::uint8_t>(green),
                      static_cast<std::uint8_t>(blue));
    const auto from_end = [&](float dx, float dy, float at_x, float at_y) {
        return std::hypot(dx - at_x * radius, dy - at_y * radius);
    };
    const int last = std::min(pixels.last_y, static_cast<int>(y + outer));
    for (int row = std::max(pixels.first, static_cast<int>(y - outer)); row <= last; ++row) {
        const float dy    = static_cast<float>(row) + 0.5F - y;
        const float space = outer * outer - dy * dy;
        if (space <= 0.0F) {
            continue;
        }
        const float reach  = std::sqrt(space);
        const float hollow = inner * inner - dy * dy;
        const float skip   = hollow > 0.0F ? std::sqrt(hollow) : 0.0F;
        auto* const line   = pixels.row(row);
        const int right    = std::min(pixels.last_x, static_cast<int>(x + reach));
        for (int at = std::max(pixels.first, static_cast<int>(x - reach)); at <= right; ++at) {
            const float dx = static_cast<float>(at) + 0.5F - x;
            if (std::fabs(dx) < skip - 1.0F) {
                at = static_cast<int>(x + skip - 1.0F);
                continue;
            }
            float distance = std::fabs(std::sqrt(dx * dx + dy * dy) - radius);
            if (!whole) {
                const bool before = dx * end_y - dy * end_x >= 0.0F;
                const bool inside = amount <= 0.5F ? dx >= 0.0F && before : dx >= 0.0F || before;
                if (!inside) {
                    distance = std::min(from_end(dx, dy, 0.0F, -1.0F), from_end(dx, dy, end_x, end_y));
                }
            }
            const int cover = static_cast<int>(std::clamp(half + 0.5F - distance, 0.0F, 1.0F) * 256.0F);
            if (cover <= 0) {
                continue;
            }
            auto& pixel     = line[at];
            const auto over = [cover](int under, int value) {
                return static_cast<std::uint8_t>(under + ((value - under) * cover >> 8));
            };
            pixel =
                cover >= 255 ? solid : Pixel(over(pixel.R8(), red), over(pixel.G8(), green), over(pixel.B8(), blue));
        }
    }
}

}  // namespace

void drawRing(gfx::Canvas& canvas, const Ring& ring, float amount, std::uint32_t color)
{
    if (amount <= 0.0F) {
        return;
    }
    color = canvas.tint(color);
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        fill<lgfx::rgb565_t>(canvas, ring, amount, color);
    } else {
        fill<lgfx::swap565_t>(canvas, ring, amount, color);
    }
}

void fillBand(gfx::Canvas& canvas, float x, float y, float outer, float inner, float start, float end,
              std::uint32_t color)
{
    const float scale = canvas.scale();
    const int radius  = static_cast<int>(std::lround(outer * scale));
    const float hole  = inner * scale;
    const int center  = static_cast<int>(std::lround(canvas.pixelX(x)));
    const int middle  = static_cast<int>(std::lround(canvas.pixelY(y)));
    const Sector sector(radius, start - 90.0F, end - 90.0F);
    auto& pixels = canvas.pixels();
    pixels.setColor(canvas.tint(color));
    pixels.startWrite();
    for (int row = -radius; row <= radius; ++row) {
        const auto span = sector.row(row);
        const auto put  = [&](int first, int last) {
            if (last >= first) {
                pixels.writeFastHLine(center + first, middle + row, last - first + 1);
            }
        };
        const float rest = hole * hole - static_cast<float>(row * row);
        if (rest <= 0.0F) {
            put(span.first, span.last);
            continue;
        }
        const int edge = static_cast<int>(std::ceil(std::sqrt(rest)));
        put(span.first, std::min(span.last, -edge));
        put(std::max(span.first, edge), span.last);
    }
    pixels.endWrite();
}

}  // namespace gfx
