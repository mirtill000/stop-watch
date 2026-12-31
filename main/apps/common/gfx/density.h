/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>
#include <hal/round_screen.h>

// From the coordinates of the apps to the pixels of the panel, for what is drawn as sharp as the glass. The side of the
// square goes from 240 to 330: eleven pixels for eight coordinates. No dependency on the hardware.
namespace density {

inline constexpr int Numerator   = 11;
inline constexpr int Denominator = 8;
static_assert(round_screen::CanvasSize * Numerator == round_screen::PictureSize * Denominator);

// Where the side of a rectangle goes: two that touch still do.
constexpr int edge(int value)
{
    // The shift goes down also below zero.
    return (value * Numerator * 2 + Denominator) >> 4;
}

// The pixel in the middle of this one.
constexpr int center(int value)
{
    return ((2 * value + 1) * Numerator) >> 4;
}

// Something that is there never disappears.
constexpr int length(int value)
{
    const int scaled = edge(value);
    return value > 0 && scaled < 1 ? 1 : scaled;
}

constexpr float real(float value)
{
    return value * static_cast<float>(Numerator) / static_cast<float>(Denominator);
}

// Back to the coordinates of the apps, never less than the truth.
constexpr int measured(int pixels)
{
    return (pixels * Denominator + Numerator - 1) / Numerator;
}

struct Rectangle {
    int x      = 0;
    int y      = 0;
    int width  = 0;
    int height = 0;
};

// What reaches the edge of the glass goes a little beyond it: the picture may be moved by some pixels.
inline constexpr int Beyond = 8;

constexpr void stretch(int first, int size, int& start, int& width)
{
    constexpr int First = -round_screen::CanvasMargin;
    constexpr int End   = round_screen::CanvasSize + round_screen::CanvasMargin;
    if (size <= 0) {
        start = edge(first);
        width = 0;
        return;
    }
    start         = edge(first) - (first <= First ? Beyond : 0);
    const int end = edge(first + size) + (first + size >= End ? Beyond : 0);
    width         = end > start ? end - start : 1;
}

constexpr Rectangle rectangle(int x, int y, int width, int height)
{
    Rectangle result;
    stretch(x, width, result.x, result.width);
    stretch(y, height, result.y, result.height);
    return result;
}

}  // namespace density
