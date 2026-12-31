/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "polygon.h"

#include <cstdint>

namespace gfx {
class Canvas;
}

namespace gfx {

// With soft edges, on what is already drawn. Parts out of the canvas are cut.
void fillPolygon(gfx::Canvas& canvas, const Polygon& polygon, std::uint32_t color);

}  // namespace gfx
