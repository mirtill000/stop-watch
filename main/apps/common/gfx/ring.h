/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <apps/common/gfx/canvas.h>
#include <cstdint>

namespace gfx {

// In the coordinates of the canvas. The radius is that of the middle of the ring.
struct Ring {
    float x      = 120.0F;
    float y      = 120.0F;
    float radius = 100.0F;
    float width  = 10.0F;
};

// A part of a ring with round ends and soft edges, clockwise from the top. The amount goes from 0 to 1.
void drawRing(gfx::Canvas& canvas, const Ring& ring, float amount, std::uint32_t color);

}  // namespace gfx
