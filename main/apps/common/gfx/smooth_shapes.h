/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

namespace gfx {

class Canvas;

// The same shapes of the library, pixel by pixel, written straight into the memory of the canvas. The library passes
// through five functions for each pixel of an edge: in a game that was most of the time of a picture. In the pixels of
// the canvas, with a color that is already tinted.
namespace smooth {

void fillRoundRect(Canvas& canvas, int x, int y, int width, int height, int radius, std::uint32_t color);
// A line with round ends, each one with its radius. Unlike the one of the library it leaves the clip rectangle alone.
void drawWedge(Canvas& canvas, float ax, float ay, float bx, float by, float start, float end, std::uint32_t color);

}  // namespace smooth
}  // namespace gfx
