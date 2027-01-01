/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "discs.h"

#include "canvas_pixels.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/fill_row.h>
#include <cmath>

namespace gfx {

namespace {

struct Rgb {
    explicit Rgb(std::uint32_t color)
        : red(static_cast<int>(color >> 16U & 0xFFU)),
          green(static_cast<int>(color >> 8U & 0xFFU)),
          blue(static_cast<int>(color & 0xFFU))
    {
    }

    template <typename Pixel>
    Pixel mixed(const Rgb& over, float cover) const
    {
        const int part = static_cast<int>(cover * 256.0F);
        const auto mix = [part](int under, int value) {
            return static_cast<std::uint8_t>(under + ((value - under) * part >> 8));
        };
        return Pixel(mix(red, over.red), mix(green, over.green), mix(blue, over.blue));
    }

    int red;
    int green;
    int blue;
};

// Half of a row that is within this distance from the middle, or less than zero.
float reach(float radius, float down)
{
    const float space = radius * radius - down * down;
    return radius > 0.0F && space > 0.0F ? std::sqrt(space) : -1.0F;
}

template <typename Pixel>
void fillPixels(Pixel* to, int count, const Pixel& color)
{
    static_assert(sizeof(Pixel) == sizeof(std::uint16_t));
    fillRow(reinterpret_cast<std::uint16_t*>(to), count, color.raw);
}

template <typename Pixel>
void fill(Canvas& canvas, float x, float y, std::uint32_t background, std::initializer_list<Disc> discs)
{
    const CanvasPixels<Pixel> pixels(canvas);
    const float scale  = canvas.scale();
    const float middle = canvas.pixelX(x) - 0.5F;
    const float center = canvas.pixelY(y) - 0.5F;
    for (int row = pixels.first; row <= pixels.last_y; ++row) {
        auto* const line = pixels.row(row);
        const float down = static_cast<float>(row) - center;
        // What is still to be written, on both sides of the middle.
        int left  = pixels.first;
        int right = pixels.last_x;
        Rgb under(canvas.tint(background));
        for (const auto& disc : discs) {
            const float radius = disc.radius * scale;
            const float outer  = reach(radius + 0.5F, down);
            if (outer < 0.0F) {
                break;
            }
            const Rgb over(canvas.tint(disc.color));
            const auto plain = under.mixed<Pixel>(under, 0.0F);
            const int from   = std::max(left, static_cast<int>(std::ceil(middle - outer)));
            const int to     = std::min(right, static_cast<int>(std::floor(middle + outer)));
            // The middle may be out of the canvas, and with it both ends of the circle.
            const int before = std::min(from, right + 1);
            fillPixels(line + left, before - left, plain);
            left            = std::max(left, before);
            const int after = std::max(to, left - 1);
            fillPixels(line + after + 1, right - after, plain);
            right              = std::min(right, after);
            const float inner  = reach(radius - 0.5F, down);
            const int soft_end = inner < 0.0F ? to + 1 : static_cast<int>(std::ceil(middle - inner));
            const int soft     = inner < 0.0F ? to : static_cast<int>(std::floor(middle + inner));
            const auto edge    = [&](int at) {
                const float distance = std::hypot(static_cast<float>(at) - middle, down);
                line[at]             = under.mixed<Pixel>(over, std::clamp(radius + 0.5F - distance, 0.0F, 1.0F));
            };
            for (; left < soft_end && left <= right; ++left) {
                edge(left);
            }
            for (; right > soft && right >= left; --right) {
                edge(right);
            }
            under = over;
        }
        const auto plain = under.mixed<Pixel>(under, 0.0F);
        fillPixels(line + left, right - left + 1, plain);
    }
}

}  // namespace

void fillDiscs(Canvas& canvas, float x, float y, std::uint32_t background, std::initializer_list<Disc> discs)
{
    if (canvas.getBuffer() == nullptr) {
        return;
    }
    canvas.beginScreen(background);
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        fill<lgfx::rgb565_t>(canvas, x, y, background, discs);
    } else {
        fill<lgfx::swap565_t>(canvas, x, y, background, discs);
    }
}

}  // namespace gfx
