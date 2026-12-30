/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <hal/round_screen.h>

// What is seen of the canvas on the round display. Texts and controls stay between 0 and 240, that no edge cuts;
// pictures, backgrounds and what moves go on up to the glass.
namespace glass {

// The first and the last coordinate that are seen, on both axes.
inline constexpr int First = -round_screen::CanvasMargin;
inline constexpr int Last  = round_screen::CanvasSize + round_screen::CanvasMargin - 1;
inline constexpr int Size  = round_screen::BufferSize;

inline constexpr float Middle = static_cast<float>(round_screen::CanvasSize) / 2.0F;
// From the middle to the edge.
inline constexpr float Radius = Middle * static_cast<float>(round_screen::PanelSize) / round_screen::PictureSize;

// Whether something as large as this rectangle can be seen.
constexpr bool shows(int x, int y, int width, int height)
{
    return x <= Last && x + width > First && y <= Last && y + height > First;
}

// The same for what has this radius around a point.
constexpr bool showsAround(float x, float y, float radius)
{
    const float dx = x - Middle;
    const float dy = y - Middle;
    return dx * dx + dy * dy < (Radius + radius) * (Radius + radius);
}

}  // namespace glass
