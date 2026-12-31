/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "round_screen.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {

// The three parts of a color, with room between them to multiply all of them at once.
constexpr std::uint32_t WideMask = 0x07E0F81F;

// Half of a unit in each of them, when they are multiplied by 32.
constexpr std::uint32_t WideHalf = 16U | 16U << 11U | 16U << 21U;

std::uint32_t swapBytes(std::uint32_t color)
{
    return (color << 8 | color >> 8) & 0xFFFFU;
}

template <bool Swapped>
inline std::uint32_t spread(std::uint32_t color)
{
    if (Swapped) {
        color = swapBytes(color);
    }
    return (color | color << 16) & WideMask;
}

// Between two different colors. The weight goes from 0 to 32.
template <bool Swapped>
inline __attribute__((always_inline)) std::uint16_t blend(std::uint32_t from, std::uint32_t to, std::uint32_t weight)
{
    const std::uint32_t wide =
        ((spread<Swapped>(from) * (32 - weight) + spread<Swapped>(to) * weight + WideHalf) >> 5) & WideMask;
    const std::uint32_t color = (wide | wide >> 16) & 0xFFFFU;
    return static_cast<std::uint16_t>(Swapped ? swapBytes(color) : color);
}

// Two pixels at once. ESP-IDF makes a call of each memcpy, even of four bytes.
using Pair = std::uint32_t __attribute__((may_alias));

inline std::uint32_t readPair(const std::uint16_t* pixels)
{
    return *reinterpret_cast<const Pair*>(pixels);
}

inline void writePair(std::uint16_t* pixels, std::uint32_t pair)
{
    *reinterpret_cast<Pair*>(pixels) = pair;
}

bool isEven(const std::uint16_t* pixels)
{
    return reinterpret_cast<std::uintptr_t>(pixels) % 4 == 0;
}

void fillColor(std::uint16_t* pixels, int count, std::uint16_t color)
{
    if (count > 0 && !isEven(pixels)) {
        *pixels++ = color;
        --count;
    }
    const std::uint32_t pair = static_cast<std::uint32_t>(color) << 16 | color;
    for (; count >= 2; count -= 2, pixels += 2) {
        writePair(pixels, pair);
    }
    if (count > 0) {
        *pixels = color;
    }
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

Renderer::Renderer(bool swapped, Shown* shown) : _swapped(swapped), _shown(shown)
{
    // From the middle of a pixel to the middle of another one, in 1/64 of a pixel. The middle of the canvas stays
    // there.
    for (int index = 0; index < PanelSize; ++index) {
        const int place =
            ((2 * index + 1 - PanelSize) * CanvasSize * 32 + BufferSize * 32 * PictureSize) / PictureSize - 32;
        _places[static_cast<std::size_t>(index)] = {static_cast<std::uint16_t>(place / 64),
                                                    static_cast<std::uint16_t>(place % 64 / 2)};
    }
    for (int index = PanelSize; index-- > 0;) {
        const auto from = _places[static_cast<std::size_t>(index)].index;
        std::fill_n(_starts.begin(), from + 1, static_cast<std::uint16_t>(index));
    }
    std::fill(_starts.begin() + _places.back().index + 1, _starts.end(), std::uint16_t{PanelSize});
    for (int row = 0; row < PanelSize; ++row) {
        const int y = 2 * row + 1 - PanelSize;
        int x       = 0;
        while (x < PanelSize / 2 && (2 * x + 1 - PanelSize) * (2 * x + 1 - PanelSize) + y * y > PanelSize * PanelSize) {
            ++x;
        }
        _inside[static_cast<std::size_t>(row)] = static_cast<std::uint16_t>(x);
    }
}

void Renderer::begin(const std::uint16_t* buffer, int rotation, bool dense, const EdgeLight& edge)
{
    prepareEdge(edge);
    _dense       = dense;
    _side        = dense ? PanelSize : BufferSize;
    _buffer      = buffer;
    _rotation    = rotation & 3;
    _block_start = -1;
}

// A row as it is seen on the panel.
const std::uint16_t* Renderer::canvasRow(int row)
{
    const int side = _side;
    const int last = side - 1;
    if (_rotation == 0) {
        return _buffer + row * side;
    }
    const int block_rows = _dense ? StripRows : BlockRows;
    const int start      = row / block_rows * block_rows;
    if (_block_start != start) {
        _block_start    = start;
        const int count = std::min(block_rows, side - start);
        for (int line = 0; line < side; ++line) {
            auto* target = _block.data() + line;
            if (_rotation == 1) {
                const auto* source = _buffer + (last - line) * side + start;
                for (int index = 0; index < count; ++index) {
                    target[index * side] = source[index];
                }
            } else if (_rotation == 3) {
                const auto* source = _buffer + line * side + last - start;
                for (int index = 0; index < count; ++index) {
                    target[index * side] = source[-index];
                }
            }
        }
        if (_rotation == 2) {
            for (int index = 0; index < count; ++index) {
                const auto* source = _buffer + (last - start - index) * side;
                std::reverse_copy(source, source + side, _block.data() + index * side);
            }
        }
    }
    return _block.data() + (row - start) * side;
}

int Renderer::lastPixel(int panel) const
{
    return _dense ? panel : std::min<int>(_places[static_cast<std::size_t>(panel)].index + 1, BufferSize - 1);
}

void Renderer::skipShown(int index, Strip& strip)
{
    constexpr int SmallestStrip = 8;
    constexpr int Block         = Shown::BlockPixels;
    const int first_block       = firstPixel(strip.x) / Block;
    const int last_block        = lastPixel(strip.x + strip.width - 1) / Block;
    const int last_row          = lastPixel(strip.y + strip.height - 1);
    Shown::Row sums             = {};
    constexpr std::uint32_t Mix = 0x9E3779B1U;
    for (int row = firstPixel(strip.y); row <= last_row; ++row) {
        const auto* const pixels = canvasRow(row);
        const auto* source       = pixels + first_block * Block;
        for (int block = first_block; block <= last_block; ++block) {
            // Each step can be undone, so that one change is always noticed, and two of them never cancel by habit.
            std::uint32_t sum     = sums[static_cast<std::size_t>(block)];
            const auto* const end = pixels + std::min((block + 1) * Block, _side);
            for (; source != end; source += 2) {
                sum = (sum ^ readPair(source)) * Mix;
                sum ^= sum >> 15;
            }
            sums[static_cast<std::size_t>(block)] = sum;
        }
    }
    if (_edge.isOn()) {
        // The row that is the farthest from the middle has the longest part of the ring.
        const int farthest  = strip.y + strip.height / 2 < PanelSize / 2 ? strip.y : strip.y + strip.height - 1;
        const int ring      = _ring[static_cast<std::size_t>(farthest)];
        const int left_end  = lastPixel(ring) / Block;
        const int right_end = firstPixel(PanelSize - 1 - ring) / Block;
        const auto left     = edgeState(strip, false);
        const auto right    = edgeState(strip, true);
        for (int block = first_block; block <= last_block; ++block) {
            auto& sum = sums[static_cast<std::size_t>(block)];
            sum ^= block <= left_end ? left : 0U;
            sum = block >= right_end ? (sum ^ right) * Mix : sum;
        }
    }
    auto& shown = _shown->row(index);
    int first   = Shown::Blocks;
    int last    = -1;
    for (int block = first_block; block <= last_block; ++block) {
        const auto at = static_cast<std::size_t>(block);
        // Zero means unknown.
        const std::uint32_t sum = sums[at] | 1U;
        if (shown[at] != sum) {
            shown[at] = sum;
            first     = std::min(first, block);
            last      = block;
        }
    }
    if (last < 0) {
        strip.width = 0;
        return;
    }
    // A pixel comes from the one at its place and from the next one.
    const int start = strip.x;
    const int end   = strip.x + strip.width;
    const int left  = _dense || first == 0 ? first * Block : _starts[static_cast<std::size_t>(first * Block - 1)];
    const int right = _dense ? (last + 1) * Block : _starts[static_cast<std::size_t>((last + 1) * Block)];
    strip.x         = std::max(strip.x, left & ~1);
    strip.width     = std::min(end, (right + 1) & ~1) - strip.x;
    // The bus sends a few bytes in another way, that is not for two cores.
    if (strip.width < SmallestStrip) {
        strip.x     = std::clamp(strip.x, start, end - SmallestStrip);
        strip.width = SmallestStrip;
    }
}

template <bool Swapped>
void Renderer::widen(int row, int first, int last, WideLine& wide)
{
    const auto* source = canvasRow(row);
    int x              = first;
    int from           = _places[static_cast<std::size_t>(first)].index;
    while (x < last) {
        const std::uint16_t color = source[from];
        int end                   = from;
        while (end + 1 < BufferSize && source[end + 1] == color) {
            ++end;
        }
        // Between two equal pixels there is nothing to mix.
        const int same = std::min<int>(_starts[static_cast<std::size_t>(end)], last);
        if (same > x) {
            fillColor(wide.data() + x, same - x, color);
            x = same;
        }
        if (end + 1 >= BufferSize) {
            fillColor(wide.data() + x, last - x, color);
            return;
        }
        const std::uint16_t next = source[end + 1];
        for (; x < last && _places[static_cast<std::size_t>(x)].index == end; ++x) {
            wide[static_cast<std::size_t>(x)] =
                blend<Swapped>(color, next, _places[static_cast<std::size_t>(x)].weight);
        }
        from = end + 1;
    }
}

template <bool Swapped>
void Renderer::fillRows(const Strip& strip, std::uint16_t* pixels)
{
    const int left  = strip.x;
    const int right = strip.x + strip.width;
    std::array<int, 2> rows{-1, -1};
    const auto wideRow = [&](int row) {
        const auto kept = static_cast<std::size_t>(row & 1);
        if (rows[kept] != row) {
            rows[kept] = row;
            widen<Swapped>(row, left, right, _wide[kept]);
        }
        return _wide[kept].data();
    };
    for (int row = strip.y; row < strip.y + strip.height; ++row, pixels += strip.width) {
        const auto place  = _places[static_cast<std::size_t>(row)];
        const auto* upper = wideRow(place.index);
        const auto* lower = place.weight == 0 ? upper : wideRow(place.index + 1);
        const int inside  = _inside[static_cast<std::size_t>(row)];
        const int begin   = std::clamp(inside, left, right);
        const int end     = std::clamp(PanelSize - inside, begin, right);
        auto* const line  = pixels - left;
        std::fill(line + left, line + begin, std::uint16_t{0});
        std::fill(line + end, line + right, std::uint16_t{0});
        int x            = begin;
        const auto mixed = [&](int at) {
            line[at] = upper[at] == lower[at] ? upper[at] : blend<Swapped>(upper[at], lower[at], place.weight);
        };
        if (x % 2 != 0 && x < end) {
            mixed(x++);
        }
        // The left end of a strip is even, as the memory of the pixels.
        for (; x + 1 < end; x += 2) {
            const std::uint32_t pair = readPair(upper + x);
            if (pair == readPair(lower + x)) {
                writePair(line + x, pair);
            } else {
                mixed(x);
                mixed(x + 1);
            }
        }
        if (x < end) {
            mixed(x);
        }
    }
}

void Renderer::prepareEdge(const EdgeLight& edge)
{
    if (edge.isOn() && (!_edge.isOn() || edge.width != _edge.width)) {
        const int inner = PanelSize - 2 * edge.width - 2;
        for (int row = 0; row < PanelSize; ++row) {
            const int y = 2 * row + 1 - PanelSize;
            int x       = _inside[static_cast<std::size_t>(row)];
            while (x < PanelSize / 2 && (2 * x + 1 - PanelSize) * (2 * x + 1 - PanelSize) + y * y > inner * inner) {
                ++x;
            }
            _ring[static_cast<std::size_t>(row)] = static_cast<std::uint16_t>(x);
        }
    }
    if (edge.amount != _edge.amount) {
        const float angle = static_cast<float>(edge.amount) * 2.0F * 3.14159265F / EdgeLight::Whole;
        _edge_end         = {static_cast<int>(std::lround(std::sin(angle) * 1024.0F)),
                             static_cast<int>(std::lround(-std::cos(angle) * 1024.0F))};
    }
    _edge = edge;
}

bool Renderer::isLit(int x, int y) const
{
    if (_edge.amount <= 0 || _edge.amount >= EdgeLight::Whole) {
        return _edge.amount > 0;
    }
    // As the picture is turned, so is the ring.
    const Point place = _rotation == 0   ? Point{x, y}
                        : _rotation == 1 ? Point{y, -x}
                        : _rotation == 2 ? Point{-x, -y}
                                         : Point{-y, x};
    const bool before = place.x * _edge_end.y - place.y * _edge_end.x >= 0;
    return _edge.amount * 2 <= EdgeLight::Whole ? place.x >= 0 && before : place.x >= 0 || before;
}

void Renderer::paintEdge(const Strip& strip, std::uint16_t* pixels) const
{
    constexpr int Whole = PanelSize * PanelSize;
    const auto mixed    = [this](std::uint16_t under, std::uint32_t over, int weight) {
        const std::uint32_t color = _swapped ? swapBytes(over) : over;
        return weight >= 32 ? static_cast<std::uint16_t>(color)
                  : _swapped   ? blend<true>(under, color, static_cast<std::uint32_t>(weight))
                               : blend<false>(under, color, static_cast<std::uint32_t>(weight));
    };
    for (int row = strip.y; row < strip.y + strip.height; ++row, pixels += strip.width) {
        const int y      = 2 * row + 1 - PanelSize;
        const int inside = _inside[static_cast<std::size_t>(row)];
        const int ring   = _ring[static_cast<std::size_t>(row)];
        const auto paint = [&](int first, int last) {
            for (int at = std::max(first, strip.x); at < std::min(last, strip.x + strip.width); ++at) {
                const int x = 2 * at + 1 - PanelSize;
                // Soft on its inner side.
                const int depth           = (Whole - x * x - y * y) * 32 / (4 * PanelSize);
                const int weight          = std::clamp(_edge.width * 32 + 16 - depth, 0, 32);
                const std::uint32_t color = isLit(x, y) ? _edge.color : _edge.track;
                if (color != 0 && weight > 0) {
                    pixels[at - strip.x] = mixed(pixels[at - strip.x], color, weight);
                }
            }
        };
        paint(inside, ring);
        paint(std::max(ring, PanelSize - ring), PanelSize - inside);
    }
}

std::uint32_t Renderer::edgeState(const Strip& strip, bool right) const
{
    std::uint32_t state = 1;
    for (int row = strip.y; row < strip.y + strip.height; ++row) {
        const int first = _inside[static_cast<std::size_t>(row)];
        const int x     = 2 * (right ? PanelSize - 1 - first : first) + 1 - PanelSize;
        state           = state << 1U | (isLit(x, 2 * row + 1 - PanelSize) ? 1U : 0U);
    }
    // Where it ends every step counts.
    const Point end = _rotation == 0   ? _edge_end
                      : _rotation == 1 ? Point{-_edge_end.y, _edge_end.x}
                      : _rotation == 2 ? Point{-_edge_end.x, -_edge_end.y}
                                       : Point{_edge_end.y, -_edge_end.x};
    const int row   = PanelSize / 2 + end.y * (PanelSize / 2) / 1024;
    const int near  = _edge.width + 4;
    if (row >= strip.y - near && row < strip.y + strip.height + near) {
        state ^= static_cast<std::uint32_t>(_edge.amount) << 12U;
    }
    return (state ^ static_cast<std::uint32_t>(_edge.color) << 16U ^ _edge.track ^
            static_cast<std::uint32_t>(_edge.width) << 8U) *
           0x9E3779B1U;
}

void Renderer::copyRows(const Strip& strip, std::uint16_t* pixels)
{
    const int left  = strip.x;
    const int right = strip.x + strip.width;
    for (int row = strip.y; row < strip.y + strip.height; ++row, pixels += strip.width) {
        const int inside   = _inside[static_cast<std::size_t>(row)];
        const int begin    = std::clamp(inside, left, right);
        const int end      = std::clamp(PanelSize - inside, begin, right);
        auto* const line   = pixels - left;
        const auto* source = canvasRow(row);
        std::fill(line + left, line + begin, std::uint16_t{0});
        std::memcpy(line + begin, source + begin, static_cast<std::size_t>(end - begin) * sizeof(std::uint16_t));
        std::fill(line + end, line + right, std::uint16_t{0});
    }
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
    if (_shown != nullptr) {
        skipShown(index, strip);
    }
    if (strip.width > 0 && _dense) {
        copyRows(strip, pixels);
    } else if (strip.width > 0) {
        _swapped ? fillRows<true>(strip, pixels) : fillRows<false>(strip, pixels);
    }
    if (strip.width > 0 && _edge.isOn()) {
        paintEdge(strip, pixels);
    }
    return strip;
}

}  // namespace round_screen
