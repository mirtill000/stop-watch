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

// With hard edges, the same pixels as the library: two at a time, and without reading what was just written.
void fillRect(Canvas& canvas, int x, int y, int width, int height, std::uint32_t color);
// Mixed with what is below, as the library does it.
void fillRectAlpha(Canvas& canvas, int x, int y, int width, int height, std::uint8_t alpha, std::uint32_t color);
void fillTriangle(Canvas& canvas, int x0, int y0, int x1, int y1, int x2, int y2, std::uint32_t color);
void fillRoundRect(Canvas& canvas, int x, int y, int width, int height, int radius, std::uint32_t color);
// A line with round ends, each one with its radius. Unlike the one of the library it leaves the clip rectangle alone.
void drawWedge(Canvas& canvas, float ax, float ay, float bx, float by, float start, float end, std::uint32_t color);
// A part of a ring with straight ends. Degrees clockwise from the right side; a whole turn, or more, is a whole ring.
// The library tries every pixel of the half circle, and its edges are hard.
void fillArc(Canvas& canvas, float x, float y, float outer, float inner, float start, float end, std::uint32_t color);

}  // namespace smooth
}  // namespace gfx
