/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <cstddef>

namespace gfx {

// The memory of a sprite of 16 bits per pixel, with the same coordinates of its functions: below zero too, in its
// margin. On a dense canvas they are the pixels of the panel: see Canvas::pixelX().
template <typename Pixel>
class CanvasPixels {
public:
    explicit CanvasPixels(gfx::Canvas& canvas)
        : first(-static_cast<int>(canvas.pixelMargin())),
          last_x(canvas.pixelWidth() - first - 1),
          last_y(canvas.pixelHeight() - first - 1),
          _stride(canvas.pixelWidth() - 2 * first),
          _origin(static_cast<Pixel*>(canvas.getBuffer()) - static_cast<std::ptrdiff_t>(first) * (_stride + 1))
    {
    }

    // From the pixel with x = 0. The others are from first to last_x.
    Pixel* row(int y) const
    {
        return _origin + static_cast<std::ptrdiff_t>(y) * _stride;
    }

    const int first;
    const int last_x;
    const int last_y;

private:
    const std::ptrdiff_t _stride;
    Pixel* const _origin;
};

}  // namespace gfx
