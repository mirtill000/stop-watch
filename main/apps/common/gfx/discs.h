/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>
#include <initializer_list>

namespace gfx {

class Canvas;

struct Disc {
    float radius        = 0.0F;
    std::uint32_t color = 0;
};

// The whole canvas with circles around one point, the largest one first, with soft edges. Each pixel is written once:
// large circles one over the other would take most of the time of a picture.
void fillDiscs(Canvas& canvas, float x, float y, std::uint32_t background, std::initializer_list<Disc> discs);

}  // namespace gfx
