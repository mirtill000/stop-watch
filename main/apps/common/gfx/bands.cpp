/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "bands.h"

#include "canvas_pixels.h"
#include "fill_row.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/glass.h>
#include <cmath>

namespace gfx {

namespace {

template <typename Pixel>
std::uint16_t rawOf(std::uint32_t color)
{
    const Pixel pixel(static_cast<std::uint8_t>(color >> 16U), static_cast<std::uint8_t>(color >> 8U),
                      static_cast<std::uint8_t>(color));
    return pixel.raw;
}

// Half of each row that is inside the glass, and two pixels more.
const std::array<std::int16_t, glass::Size>& halves()
{
    static const auto all = [] {
        std::array<std::int16_t, glass::Size> result{};
        for (int row = 0; row < glass::Size; ++row) {
            const float down                      = static_cast<float>(glass::First + row) + 0.5F - glass::Middle;
            const float space                     = (glass::Radius + 1.0F) * (glass::Radius + 1.0F) - down * down;
            result[static_cast<std::size_t>(row)] = static_cast<std::int16_t>(
                std::min<int>(glass::Size / 2, static_cast<int>(std::sqrt(std::max(space, 0.0F))) + 2));
        }
        return result;
    }();
    return all;
}

}  // namespace

BandPainter::BandPainter(Canvas& canvas, const std::array<std::uint32_t, 3>& colors) : _colors(colors), _canvas(canvas)
{
    const bool nonswapped = (canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0;
    for (std::size_t index = 0; index < colors.size(); ++index) {
        const auto color = canvas.tint(colors[index]);
        _pixels[index]   = nonswapped ? rawOf<lgfx::rgb565_t>(color) : rawOf<lgfx::swap565_t>(color);
    }
}

void BandPainter::paint(int row, const Bands& bands)
{
    const int half   = halves()[static_cast<std::size_t>(row - glass::First)];
    const int last   = static_cast<int>(glass::Middle) + half;
    int from         = static_cast<int>(glass::Middle) - half;
    const bool fast  = !_canvas.isDense();
    auto* const line = fast ? CanvasPixels<std::uint16_t>(_canvas).row(row) : nullptr;
    for (std::size_t index = 0; index < bands.count; ++index) {
        const auto& band = bands.items[index];
        const int end    = std::min(band.end, last);
        if (end <= from) {
            continue;
        }
        if (fast) {
            fillRow(line + from, end - from, _pixels[band.tint]);
        } else {
            _canvas.fillRect(from, row, end - from, 1, _colors[band.tint]);
        }
        from = end;
    }
}

}  // namespace gfx
