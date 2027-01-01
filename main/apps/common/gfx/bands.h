/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace gfx {

class Canvas;

// A row that is made of a few colors, from left to right.
struct Bands {
    struct Band {
        // The first coordinate after it.
        int end          = 0;
        std::size_t tint = 0;
    };
    std::array<Band, 5> items{};
    std::size_t count = 0;

    void add(int end, std::size_t tint)
    {
        items[count++] = {end, tint};
    }
};

// The whole glass by rows, for a sky and what is under it. Only what can be seen, each pixel once: the large memory is
// slow, and a fifth of the canvas is out of the round glass.
class BandPainter {
public:
    BandPainter(Canvas& canvas, const std::array<std::uint32_t, 3>& colors);
    void paint(int row, const Bands& bands);

private:
    std::array<std::uint32_t, 3> _colors;
    std::array<std::uint16_t, 3> _pixels{};
    Canvas& _canvas;
};

}  // namespace gfx
