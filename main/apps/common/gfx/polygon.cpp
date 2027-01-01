/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "polygon.h"

#include <algorithm>
#include <cmath>

namespace gfx {

namespace {

// Lines measured inside each pixel.
constexpr int Lines   = 4;
constexpr float Whole = 255.0F / Lines;

// Only to the pixels between the first and the last one.
void addSpan(float from, float to, std::uint8_t* cover, int first, int last)
{
    last = std::min(last, static_cast<int>(to));
    for (int x = std::max(first, static_cast<int>(from)); x <= last; ++x) {
        const float left  = std::max(from, static_cast<float>(x));
        const float right = std::min(to, static_cast<float>(x + 1));
        const float sum   = static_cast<float>(cover[x]) + std::max(0.0F, right - left) * Whole + 0.5F;
        cover[x]          = static_cast<std::uint8_t>(std::min(255.0F, sum));
    }
}

}  // namespace

Polygon Polygon::smooth() const
{
    constexpr std::size_t Steps = 4;
    if (_count < 3 || _count * Steps > Capacity) {
        return *this;
    }
    Polygon curve;
    for (std::size_t index = 0; index < _count; ++index) {
        const Point& before = _points[(index + _count - 1) % _count];
        const Point& from   = _points[index];
        const Point& to     = _points[(index + 1) % _count];
        const Point& after  = _points[(index + 2) % _count];
        for (std::size_t step = 0; step < Steps; ++step) {
            const float t  = static_cast<float>(step) / Steps;
            const auto mix = [t](float a, float b, float c, float d) {
                return b + 0.5F * t * (c - a + t * (2.0F * a - 5.0F * b + 4.0F * c - d + t * (3.0F * (b - c) + d - a)));
            };
            curve.add({mix(before.x, from.x, to.x, after.x), mix(before.y, from.y, to.y, after.y)});
        }
    }
    return curve;
}

Polygon Polygon::grown(float border) const
{
    float area = 0.0F;
    for (std::size_t index = 0; index < _count; ++index) {
        const Point& from = _points[index];
        const Point& to   = _points[(index + 1) % _count];
        area += from.x * to.y - to.x * from.y;
    }
    const float out = area >= 0.0F ? border : -border;
    Polygon result;
    for (std::size_t index = 0; index < _count; ++index) {
        const Point& before = _points[(index + _count - 1) % _count];
        const Point& after  = _points[(index + 1) % _count];
        const float x       = after.x - before.x;
        const float y       = after.y - before.y;
        const float length  = std::max(0.001F, std::hypot(x, y));
        result.add({_points[index].x + y / length * out, _points[index].y - x / length * out});
    }
    return result;
}

RowCover coverRow(const Polygon& polygon, int row, std::uint8_t* cover, int width, int first)
{
    std::array<std::array<float, Polygon::Capacity>, Lines> crossings;
    std::array<std::size_t, Lines> counts{};
    const auto limit = static_cast<float>(width);
    float left       = limit;
    float right      = 0.0F;
    // What is inside at each line.
    float full_left  = 0.0F;
    float full_right = limit;
    for (std::size_t line = 0; line < counts.size(); ++line) {
        const float y     = static_cast<float>(row) + (static_cast<float>(line) + 0.5F) / Lines;
        auto& places      = crossings[line];
        std::size_t count = 0;
        for (std::size_t index = 0; index < polygon.size(); ++index) {
            const Point& from = polygon[index];
            const Point& to   = polygon[index + 1 == polygon.size() ? 0 : index + 1];
            if ((from.y <= y) != (to.y <= y)) {
                const float place =
                    from.x + (y - from.y) * (to.x - from.x) / (to.y - from.y) - static_cast<float>(first);
                places[count++] = std::clamp(place, 0.0F, limit);
            }
        }
        counts[line] = count;
        if (count == 2) {
            if (places[0] > places[1]) {
                std::swap(places[0], places[1]);
            }
            full_left  = std::max(full_left, places[0]);
            full_right = std::min(full_right, places[1]);
        } else {
            std::sort(places.begin(), places.begin() + static_cast<std::ptrdiff_t>(count));
            full_right = 0.0F;
        }
        if (count != 0) {
            left  = std::min(left, places[0]);
            right = std::max(right, places[count - 1]);
        }
    }
    if (right <= left) {
        return {};
    }
    RowCover result;
    result.first      = static_cast<int>(left);
    result.last       = std::min(width - 1, static_cast<int>(right));
    result.full_first = static_cast<int>(std::ceil(full_left));
    result.full_last  = static_cast<int>(full_right) - 1;
    if (result.full_first > result.full_last) {
        result.full_first = result.last + 1;
        result.full_last  = result.last;
    }
    std::fill(cover + result.first, cover + result.full_first, std::uint8_t{0});
    std::fill(cover + result.full_last + 1, cover + result.last + 1, std::uint8_t{0});
    for (std::size_t line = 0; line < counts.size(); ++line) {
        const auto& places = crossings[line];
        for (std::size_t index = 0; index + 1 < counts[line]; index += 2) {
            if (places[index + 1] > places[index]) {
                addSpan(places[index], places[index + 1], cover, result.first, result.full_first - 1);
                addSpan(places[index], places[index + 1], cover, result.full_last + 1, result.last);
            }
        }
    }
    return result;
}

}  // namespace gfx
