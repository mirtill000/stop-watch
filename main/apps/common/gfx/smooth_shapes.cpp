/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "smooth_shapes.h"

#include "canvas_pixels.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <cmath>

namespace {

// As in the library: nearly nothing is nothing, and nearly everything is everything.
constexpr float LeastCover = 1.0F / 32.0F;
constexpr float FullCover  = 1.0F - LeastCover;

template <typename Pixel>
class Brush {
public:
    Brush(gfx::Canvas& canvas, std::uint32_t color)
        : _pixels(canvas),
          _red(color >> 16U & 0xFFU),
          _green(color >> 8U & 0xFFU),
          _blue(color & 0xFFU),
          _full(static_cast<std::uint8_t>(_red), static_cast<std::uint8_t>(_green), static_cast<std::uint8_t>(_blue))
    {
        std::int32_t x      = 0;
        std::int32_t y      = 0;
        std::int32_t width  = 0;
        std::int32_t height = 0;
        canvas.pixels().getClipRect(&x, &y, &width, &height);
        left   = std::max<int>(_pixels.first, x);
        top    = std::max<int>(_pixels.first, y);
        right  = std::min<int>(_pixels.last_x, x + width - 1);
        bottom = std::min<int>(_pixels.last_y, y + height - 1);
    }

    // Within the clip rectangle.
    void mix(Pixel& pixel, float cover) const
    {
        const auto alpha          = static_cast<std::uint32_t>(cover * 255.0F);
        const std::uint32_t under = 256U - alpha;
        const std::uint32_t over  = 1U + alpha;
        pixel.set(static_cast<std::uint8_t>((_red * over + pixel.R8() * under) >> 8U),
                  static_cast<std::uint8_t>((_green * over + pixel.G8() * under) >> 8U),
                  static_cast<std::uint8_t>((_blue * over + pixel.B8() * under) >> 8U));
    }
    void mixAt(int x, int y, float cover) const
    {
        if (x >= left && x <= right && y >= top && y <= bottom) {
            mix(_pixels.row(y)[x], cover);
        }
    }
    void line(int from, int to, int y) const
    {
        from = std::max(from, left);
        to   = std::min(to, right);
        if (from <= to && y >= top && y <= bottom) {
            auto* const row = _pixels.row(y);
            std::fill(row + from, row + to + 1, _full);
        }
    }
    Pixel* row(int y) const
    {
        return _pixels.row(y);
    }
    const Pixel& full() const
    {
        return _full;
    }

    int left   = 0;
    int top    = 0;
    int right  = -1;
    int bottom = -1;

private:
    gfx::CanvasPixels<Pixel> _pixels;
    std::uint32_t _red;
    std::uint32_t _green;
    std::uint32_t _blue;
    Pixel _full;
};

template <typename Pixel>
void fillRoundRectWith(const Brush<Pixel>& brush, int x, int y, int width, int height, int radius)
{
    if (x > brush.right || y > brush.bottom || x + width < brush.left || y + height < brush.top) {
        return;
    }
    radius         = std::min({radius, width / 2, height / 2});
    const int last = x + width - 1;
    for (int row = std::max(y + radius, brush.top); row <= std::min(y + height - radius - 1, brush.bottom); ++row) {
        brush.line(x, last, row);
    }
    const int inner = radius * radius;
    const int whole = radius + 1;
    const int outer = whole * whole;
    int start       = 0;
    for (int up = 1; up <= radius; ++up) {
        const int above = y + radius - up;
        const int below = y + height - 1 - radius + up;
        int across      = start;
        for (; across < whole; ++across) {
            const int square = (whole - across) * (whole - across) + up * up;
            if (square <= inner) {
                break;
            }
            if (square >= outer) {
                continue;
            }
            const float cover = static_cast<float>(whole) - std::sqrt(static_cast<float>(square));
            if (cover > FullCover) {
                break;
            }
            start = across;
            if (cover < LeastCover) {
                continue;
            }
            const int near = x + across - 1;
            const int far  = last - across + 1;
            brush.mixAt(near, above, cover);
            brush.mixAt(far, above, cover);
            brush.mixAt(far, below, cover);
            brush.mixAt(near, below, cover);
        }
        brush.line(x + across - 1, last - across + 1, above);
        brush.line(x + across - 1, last - across + 1, below);
    }
}

template <typename Pixel>
void drawWedgeWith(const Brush<Pixel>& brush, float ax, float ay, float bx, float by, float start, float end)
{
    if (start < 0.0F || end < 0.0F) {
        return;
    }
    if (std::abs(ax - bx) < 0.01F && std::abs(ay - by) < 0.01F) {
        bx += 0.01F;
    }
    const int left   = std::max(brush.left, static_cast<int>(std::floor(std::min(ax - start, bx - end))));
    const int right  = std::min(brush.right, static_cast<int>(std::ceil(std::max(ax + start, bx + end))));
    const int top    = std::max(brush.top, static_cast<int>(std::floor(std::min(ay - start, by - end))));
    const int bottom = std::min(brush.bottom, static_cast<int>(std::ceil(std::max(ay + start, by + end))));
    if (left > right || top > bottom) {
        return;
    }
    const float across  = bx - ax;
    const float down    = by - ay;
    const float inverse = 1.0F / (across * across + down * down);
    const float change  = start - end;
    const float reach   = start + 0.5F;
    // What is surely full, or surely empty, does not need a square root.
    const float widest = std::max(reach, reach - change);
    // The part of each row that the line can touch: between the two sides of its stripe.
    const bool sloped    = std::abs(down) > 0.01F;
    const float slope    = sloped ? across / down : 0.0F;
    const float halfWide = sloped ? widest * std::sqrt(1.0F + slope * slope) + 1.0F : 0.0F;
    for (int y = top; y <= bottom; ++y) {
        int from          = left;
        int to            = right;
        const float dy    = static_cast<float>(y) - ay;
        if (sloped) {
            const float middle = ax + dy * slope;
            from               = std::max(from, static_cast<int>(std::floor(middle - halfWide)));
            to                 = std::min(to, static_cast<int>(std::ceil(middle + halfWide)));
        }
        auto* const row = brush.row(y);
        bool inside     = false;
        for (int x = from; x <= to; ++x) {
            const float dx      = static_cast<float>(x) - ax;
            const float along   = std::clamp((dx * across + dy * down) * inverse, 0.0F, 1.0F);
            const float aside_x = dx - across * along;
            const float aside_y = dy - down * along;
            const float square  = aside_x * aside_x + aside_y * aside_y;
            const float most    = reach - along * change;
            const float empty   = most - LeastCover;
            if (empty <= 0.0F || square >= empty * empty) {
                if (inside) {
                    break;
                }
                continue;
            }
            inside           = true;
            const float full = most - FullCover;
            if (full > 0.0F && square < full * full) {
                row[x] = brush.full();
            } else {
                brush.mix(row[x], std::min(most - std::sqrt(square), 1.0F));
            }
        }
    }
}

template <typename Draw>
void with(gfx::Canvas& canvas, std::uint32_t color, const Draw& draw)
{
    if (canvas.getBuffer() == nullptr) {
        return;
    }
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        draw(Brush<lgfx::rgb565_t>(canvas, color));
    } else {
        draw(Brush<lgfx::swap565_t>(canvas, color));
    }
}

}  // namespace

namespace gfx::smooth {

void fillRoundRect(Canvas& canvas, int x, int y, int width, int height, int radius, std::uint32_t color)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    with(canvas, color,
         [&](const auto& brush) { fillRoundRectWith(brush, x, y, width, height, std::max(0, radius)); });
}

void drawWedge(Canvas& canvas, float ax, float ay, float bx, float by, float start, float end, std::uint32_t color)
{
    with(canvas, color, [&](const auto& brush) { drawWedgeWith(brush, ax, ay, bx, by, start, end); });
}

}  // namespace gfx::smooth
