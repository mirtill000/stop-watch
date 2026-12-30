/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "round_screen.h"

#include <algorithm>

namespace {

// The three parts of a color, with room between them to multiply all of them at once.
constexpr std::uint32_t WideMask = 0x07E0F81F;

std::uint32_t widen(std::uint32_t color)
{
    return (color | color << 16) & WideMask;
}

std::uint16_t narrow(std::uint32_t wide)
{
    return static_cast<std::uint16_t>(wide | wide >> 16);
}

std::uint16_t swapBytes(std::uint16_t color)
{
    return static_cast<std::uint16_t>(color << 8 | color >> 8);
}

// The weight goes from 0 to 32.
std::uint32_t blend(std::uint32_t from, std::uint32_t to, std::uint32_t weight)
{
    return ((from * (32 - weight) + to * weight) >> 5) & WideMask;
}

}  // namespace

namespace round_screen {

Point toPicture(Point panel, int rotation)
{
    constexpr int Last = PanelSize - 1;
    switch (rotation & 3) {
        case 1:
            return {panel.y, Last - panel.x};
        case 2:
            return {Last - panel.x, Last - panel.y};
        case 3:
            return {Last - panel.y, panel.x};
        default:
            return panel;
    }
}

Point toCanvas(Point picture)
{
    // Rounded down also below zero.
    const auto place = [](int value) {
        const int number = (2 * value + 1 - PanelSize) * CanvasSize + CanvasSize * PictureSize;
        return number >= 0 ? number / (2 * PictureSize) : -((-number + 2 * PictureSize - 1) / (2 * PictureSize));
    };
    return {place(picture.x), place(picture.y)};
}

Point fromCanvas(Point canvas)
{
    const auto place = [](int value) { return PanelSize / 2 + (value - CanvasSize / 2) * PictureSize / CanvasSize; };
    return {place(canvas.x), place(canvas.y)};
}

Renderer::Renderer(bool swapped) : _swapped(swapped)
{
    // From the middle of a pixel to the middle of another one, in 1/64 of a pixel. The middle of the canvas stays
    // there.
    for (int index = 0; index < PanelSize; ++index) {
        const int place =
            ((2 * index + 1 - PanelSize) * CanvasSize * 32 + BufferSize * 32 * PictureSize) / PictureSize - 32;
        _places[static_cast<std::size_t>(index)] = {static_cast<std::uint16_t>(place / 64),
                                                    static_cast<std::uint16_t>(place % 64 / 2)};
    }
    for (int row = 0; row < PanelSize; ++row) {
        const int y = 2 * row + 1 - PanelSize;
        int x       = 0;
        while (x < PanelSize / 2 && (2 * x + 1 - PanelSize) * (2 * x + 1 - PanelSize) + y * y > PanelSize * PanelSize) {
            ++x;
        }
        _inside[static_cast<std::size_t>(row)] = static_cast<std::uint16_t>(x);
    }
}

void Renderer::begin(const std::uint16_t* buffer, int rotation)
{
    _buffer      = buffer;
    _rotation    = rotation & 3;
    _block_start = -1;
    _wide_rows.fill(-1);
}

// A row as it is seen on the panel.
const std::uint16_t* Renderer::canvasRow(int row)
{
    constexpr int Last = BufferSize - 1;
    if (_rotation == 0) {
        return _buffer + row * BufferSize;
    }
    const int start = row / BlockRows * BlockRows;
    if (_block_start != start) {
        _block_start    = start;
        const int count = std::min(BlockRows, BufferSize - start);
        for (int line = 0; line < BufferSize; ++line) {
            auto* target = _block.data() + line;
            if (_rotation == 1) {
                const auto* source = _buffer + (Last - line) * BufferSize + start;
                for (int index = 0; index < count; ++index) {
                    target[index * BufferSize] = source[index];
                }
            } else if (_rotation == 3) {
                const auto* source = _buffer + line * BufferSize + Last - start;
                for (int index = 0; index < count; ++index) {
                    target[index * BufferSize] = source[-index];
                }
            }
        }
        if (_rotation == 2) {
            for (int index = 0; index < count; ++index) {
                const auto* source = _buffer + (Last - start - index) * BufferSize;
                std::reverse_copy(source, source + BufferSize, _block.data() + index * BufferSize);
            }
        }
    }
    return _block.data() + (row - start) * BufferSize;
}

const Renderer::WideLine& Renderer::wideRow(int row)
{
    const auto kept = static_cast<std::size_t>(row & 1);
    auto& wide      = _wide[kept];
    if (_wide_rows[kept] == row) {
        return wide;
    }
    _wide_rows[kept]     = row;
    const auto* source   = canvasRow(row);
    const auto read      = [&](int index) { return widen(_swapped ? swapBytes(source[index]) : source[index]); };
    int known            = -1;
    std::uint32_t first  = 0;
    std::uint32_t second = 0;
    for (std::size_t index = 0; index < wide.size(); ++index) {
        const auto place = _places[index];
        if (place.index != known) {
            // The next one is already there, but at the start.
            first  = known >= 0 && place.index == known + 1 ? second : read(place.index);
            known  = place.index;
            second = known + 1 < BufferSize ? read(known + 1) : first;
        }
        wide[index] = first == second ? first : blend(first, second, place.weight);
    }
    return wide;
}

Strip Renderer::fill(int index, std::uint16_t* pixels)
{
    Strip strip;
    strip.y      = index * StripRows;
    strip.height = std::min(StripRows, PanelSize - strip.y);
    // The longest row, that is the nearest to the middle.
    const int longest = strip.y + (strip.y + strip.height / 2 < PanelSize / 2 ? strip.height - 1 : 0);
    const int edge = std::min(_inside[static_cast<std::size_t>(longest)], _inside[static_cast<std::size_t>(strip.y)]);
    strip.x        = edge & ~1;
    strip.width    = PanelSize - 2 * strip.x;
    for (int row = strip.y; row < strip.y + strip.height; ++row) {
        const auto place  = _places[static_cast<std::size_t>(row)];
        const auto* upper = wideRow(place.index).data();
        const auto* lower = place.weight == 0 ? upper : wideRow(place.index + 1).data();
        const int inside  = _inside[static_cast<std::size_t>(row)];
        auto* const line  = pixels + (row - strip.y) * strip.width - strip.x;
        std::fill(line + strip.x, line + inside, std::uint16_t{0});
        std::fill(line + PanelSize - inside, line + PanelSize - strip.x, std::uint16_t{0});
        for (int x = inside; x < PanelSize - inside; ++x) {
            const std::uint32_t first  = upper[x];
            const std::uint32_t second = lower[x];
            const std::uint16_t color  = narrow(first == second ? first : blend(first, second, place.weight));
            line[x]                    = _swapped ? swapBytes(color) : color;
        }
    }
    return strip;
}

}  // namespace round_screen
