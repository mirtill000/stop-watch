/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/glass.h>
#include <array>
#include <cstdint>

namespace gfx {

// A height for each column of the glass, such as the top of a hill.
using Skyline = std::array<std::int16_t, glass::Size>;

// What is between two of them, the lower one left out. By rows: the pixels of a column are far apart in the memory.
inline void fillBetween(Canvas& canvas, const Skyline& tops, const Skyline& bottoms, std::uint32_t color)
{
    int first      = glass::Last + 1;
    int last       = glass::First - 1;
    int full_first = glass::First;
    int full_last  = glass::Last;
    for (std::size_t column = 0; column < tops.size(); ++column) {
        const int top    = tops[column];
        const int bottom = bottoms[column] - 1;
        full_first       = std::max(full_first, top);
        full_last        = std::min(full_last, bottom);
        if (top <= bottom) {
            first = std::min(first, top);
            last  = std::max(last, bottom);
        }
    }
    first = std::max(first, glass::First);
    last  = std::min(last, glass::Last);
    for (int row = first; row <= last; ++row) {
        if (row >= full_first && row <= full_last) {
            // All of it, for more than one row.
            canvas.fillRect(glass::First, row, glass::Size, full_last - row + 1, color);
            row = full_last;
            continue;
        }
        for (std::size_t column = 0; column < tops.size();) {
            const auto inside = [&](std::size_t place) { return row >= tops[place] && row < bottoms[place]; };
            if (!inside(column)) {
                ++column;
                continue;
            }
            const std::size_t start = column;
            while (column < tops.size() && inside(column)) {
                ++column;
            }
            canvas.fillRect(glass::First + static_cast<int>(start), row, static_cast<int>(column - start), 1, color);
        }
    }
}

}  // namespace gfx
