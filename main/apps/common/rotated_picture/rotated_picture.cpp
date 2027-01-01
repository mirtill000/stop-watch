/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "rotated_picture.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {

constexpr float Radians     = 3.14159265F / 180.0F;
constexpr int FractionBits  = 16;
constexpr float One         = static_cast<float>(1 << FractionBits);
constexpr std::uint32_t Mix = 0x07E0F81FU;

std::uint16_t exchange(std::uint16_t color, bool swapped)
{
    return swapped ? static_cast<std::uint16_t>((color >> 8U) | (color << 8U)) : color;
}

// Red, green and blue apart, with room for a product by 32.
std::uint32_t spread(std::uint16_t color)
{
    return (color | (static_cast<std::uint32_t>(color) << 16U)) & Mix;
}

std::uint32_t blend(std::uint32_t first, std::uint32_t second, std::uint32_t part)
{
    return ((first * (32U - part) + second * part) >> 5U) & Mix;
}

// The steps, from the first to the last one, where a place that moves by the same amount stays within two values.
void keepInside(std::int32_t place, std::int32_t step, std::int32_t lowest, std::int32_t highest, int& from, int& to)
{
    if (step == 0) {
        if (place < lowest || place > highest) {
            to = from - 1;
        }
        return;
    }
    // Forward, whatever the direction.
    const std::int32_t way    = step > 0 ? 1 : -1;
    const std::int32_t length = step * way;
    const std::int32_t start  = (step > 0 ? lowest - place : place - highest);
    const std::int32_t end    = (step > 0 ? highest - place : place - lowest);
    if (end < 0) {
        to = from - 1;
        return;
    }
    if (start > 0) {
        from = std::max<int>(from, (start + length - 1) / length);
    }
    to = std::min<int>(to, end / length);
}

}  // namespace

namespace rotated_picture {

void draw(const Picture& source, const Picture& target, float x, float y, float degrees)
{
    if (source.pixels == nullptr || target.pixels == nullptr || source.width < 2 || source.height < 2) {
        return;
    }
    const float sine        = std::sin(degrees * Radians);
    const float cosine      = std::cos(degrees * Radians);
    const float half_width  = static_cast<float>(source.width) / 2.0F;
    const float half_height = static_cast<float>(source.height) / 2.0F;
    const auto margin       = static_cast<float>(source.margin);
    const float reach_x     = std::abs(cosine) * (half_width + margin) + std::abs(sine) * (half_height + margin);
    const float reach_y     = std::abs(sine) * (half_width + margin) + std::abs(cosine) * (half_height + margin);
    const int left          = std::max(-target.margin, static_cast<int>(std::floor(x - reach_x)));
    const int right         = std::min(target.width + target.margin - 1, static_cast<int>(std::ceil(x + reach_x)));
    const int top           = std::max(-target.margin, static_cast<int>(std::floor(y - reach_y)));
    const int bottom        = std::min(target.height + target.margin - 1, static_cast<int>(std::ceil(y + reach_y)));

    // Movement in the source for each pixel to the right.
    const auto step_x                  = static_cast<std::int32_t>(std::lround(cosine * One));
    const auto step_y                  = static_cast<std::int32_t>(std::lround(-sine * One));
    const auto last_x                  = static_cast<std::int32_t>(source.width + source.margin - 1) << FractionBits;
    const auto last_y                  = static_cast<std::int32_t>(source.height + source.margin - 1) << FractionBits;
    const std::int32_t first           = -(static_cast<std::int32_t>(source.margin) << FractionBits);
    const std::ptrdiff_t source_stride = source.width + 2 * source.margin;
    const std::ptrdiff_t target_stride = target.width + 2 * target.margin;
    // Half a pixel of border is drawn too.
    constexpr std::int32_t Border = 1 << (FractionBits - 1);

    for (int row = top; row <= bottom; ++row) {
        const float from_x = static_cast<float>(left) + 0.5F - x;
        const float from_y = static_cast<float>(row) + 0.5F - y;
        auto place_x =
            static_cast<std::int32_t>(std::lround((from_x * cosine + from_y * sine + half_width - 0.5F) * One));
        auto place_y =
            static_cast<std::int32_t>(std::lround((from_y * cosine - from_x * sine + half_height - 0.5F) * One));
        // The first and the last pixel of this row that fall on the picture.
        int from = 0;
        int to   = right - left;
        keepInside(place_x, step_x, first - Border, last_x + Border, from, to);
        keepInside(place_y, step_y, first - Border, last_y + Border, from, to);
        // Of them, those that need no check for the next pixel, to the right and below.
        int inner_from = from;
        int inner_to   = to;
        keepInside(place_x, step_x, first, last_x - 1, inner_from, inner_to);
        keepInside(place_y, step_y, first, last_y - 1, inner_from, inner_to);
        if (inner_from > inner_to) {
            inner_from = to + 1;
            inner_to   = to;
        }
        std::uint16_t* const line = target.pixels + row * target_stride + left;
        const auto draw           = [&](int begin, int end, bool inner) {
            std::int32_t at_x = place_x + begin * step_x;
            std::int32_t at_y = place_y + begin * step_y;
            for (int column = begin; column <= end; ++column, at_x += step_x, at_y += step_y) {
                const std::int32_t inside_x = inner ? at_x : std::clamp<std::int32_t>(at_x, first, last_x - 1);
                const std::int32_t inside_y = inner ? at_y : std::clamp<std::int32_t>(at_y, first, last_y - 1);
                const std::uint16_t* near =
                    source.pixels + (inside_y >> FractionBits) * source_stride + (inside_x >> FractionBits);
                const std::uint16_t* below = near + source_stride;
                std::uint16_t result       = *near;
                // Most of a picture is made of plain areas.
                if (near[1] != result || below[0] != result || below[1] != result) {
                    const auto part_x = static_cast<std::uint32_t>(inside_x >> (FractionBits - 5)) & 31U;
                    const auto part_y = static_cast<std::uint32_t>(inside_y >> (FractionBits - 5)) & 31U;
                    const std::uint32_t upper = blend(spread(exchange(near[0], source.swapped)),
                                                      spread(exchange(near[1], source.swapped)), part_x);
                    const std::uint32_t lower = blend(spread(exchange(below[0], source.swapped)),
                                                      spread(exchange(below[1], source.swapped)), part_x);
                    const std::uint32_t mixed = blend(upper, lower, part_y);
                    result = exchange(static_cast<std::uint16_t>(mixed | (mixed >> 16U)), source.swapped);
                }
                line[column] = result;
            }
        };
        draw(from, inner_from - 1, false);
        draw(inner_from, inner_to, true);
        draw(inner_to + 1, to, false);
    }
}

}  // namespace rotated_picture
