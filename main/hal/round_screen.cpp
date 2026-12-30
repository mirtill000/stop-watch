/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "round_screen.h"

#include <algorithm>
#include <cstdlib>

namespace {

using namespace round_screen;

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

// The weight goes from 0 to 32.
std::uint32_t blend(std::uint32_t from, std::uint32_t to, std::uint32_t weight)
{
    return ((from * (32 - weight) + to * weight) >> 5) & WideMask;
}

// The next step of a gradient, and not another shape.
bool near(std::uint16_t first, std::uint16_t second)
{
    constexpr int Step = 3;
    return std::abs((first >> 11) - (second >> 11)) <= Step &&
           std::abs((first >> 6 & 0x1f) - (second >> 6 & 0x1f)) <= Step &&
           std::abs((first & 0x1f) - (second & 0x1f)) <= Step;
}

// Shorter ones are shapes on the background. One at the end goes on behind the edge.
constexpr int ShortestPart    = 48;
constexpr int ShortestEndPart = 30;
// A card of a list, as it scrolls beyond the edge, is this long at least. The background is at both its ends.
constexpr int ShortestCard = 150;
constexpr int ShortestSide = 8;

struct Part {
    int start  = 0;
    int end    = 0;
    int weight = 0;
};

// Whether the edge is one long card between two ends of the same color.
bool isCard(const std::uint16_t* edge)
{
    int start = 0;
    int end   = CanvasSize;
    while (start < CanvasSize && edge[start] == edge[0]) {
        ++start;
    }
    while (end > start && edge[end - 1] == edge[0]) {
        --end;
    }
    return start >= ShortestSide && CanvasSize - end >= ShortestSide && end - start >= ShortestCard;
}

int colorPlace(std::uint16_t color)
{
    return (color >> 13) << 6 | (color >> 8 & 0x7) << 3 | (color >> 2 & 0x7);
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

void backgroundOf(const std::uint16_t* edge, std::uint16_t* colors)
{
    if (isCard(edge)) {
        std::fill(colors, colors + CanvasSize, edge[0]);
        return;
    }
    std::copy(edge, edge + CanvasSize, colors);
    // How much of the edge has almost each color.
    std::array<std::uint8_t, 512> amounts{};
    for (int index = 0; index < CanvasSize; ++index) {
        ++amounts[static_cast<std::size_t>(colorPlace(edge[index]))];
    }
    std::array<Part, CanvasSize> parts;
    int count = 0;
    for (int index = 0; index < CanvasSize; ++index) {
        const int weight = amounts[static_cast<std::size_t>(colorPlace(edge[index]))];
        if (index > 0 && near(edge[index - 1], edge[index])) {
            auto& part  = parts[static_cast<std::size_t>(count - 1)];
            part.end    = index + 1;
            part.weight = std::max(part.weight, weight);
        } else {
            parts[static_cast<std::size_t>(count++)] = {index, index + 1, weight};
        }
    }
    while (count > 1) {
        // The short part with the rarest color takes the color of its commonest neighbour.
        int rarest = -1;
        for (int index = 0; index < count; ++index) {
            const auto& part   = parts[static_cast<std::size_t>(index)];
            const int shortest = index == 0 || index == count - 1 ? ShortestEndPart : ShortestPart;
            if (part.end - part.start < shortest &&
                (rarest < 0 || part.weight < parts[static_cast<std::size_t>(rarest)].weight)) {
                rarest = index;
            }
        }
        if (rarest < 0) {
            return;
        }
        const auto at    = parts.begin() + rarest;
        const bool after = rarest == 0 || (rarest < count - 1 && (at + 1)->weight > (at - 1)->weight);
        const auto to    = after ? at + 1 : at - 1;
        std::fill(colors + at->start, colors + at->end, after ? colors[to->start] : colors[to->end - 1]);
        to->start = std::min(to->start, at->start);
        to->end   = std::max(to->end, at->end);
        std::copy(at + 1, parts.begin() + count, at);
        --count;
        // The two that were divided can now be one.
        const int joined = after ? rarest : rarest - 1;
        const int left   = after ? joined - 1 : joined;
        if (left >= 0 && left + 1 < count) {
            auto& first        = parts[static_cast<std::size_t>(left)];
            const auto& second = parts[static_cast<std::size_t>(left + 1)];
            if (near(colors[first.end - 1], colors[second.start])) {
                first.end    = second.end;
                first.weight = std::max(first.weight, second.weight);
                std::copy(parts.begin() + left + 2, parts.begin() + count, parts.begin() + left + 1);
                --count;
            }
        }
    }
}

Renderer::Renderer(bool swapped) : _swapped(swapped)
{
    for (int index = 0; index < PictureSize; ++index) {
        // From the middle of a pixel to the middle of another one, in 1/64 of a pixel.
        const int place = std::clamp((2 * index + 1) * CanvasSize * 32 / PictureSize - 32, 0, (CanvasSize - 1) * 64);
        _places[static_cast<std::size_t>(index)] = {static_cast<std::uint16_t>(place / 64),
                                                    static_cast<std::uint8_t>(place % 64 / 2)};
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

// Rows and columns are those of the picture as it is seen on the panel.
void Renderer::readRow(int row, CanvasLine& line) const
{
    constexpr int Last          = CanvasSize - 1;
    const std::uint16_t* source = _canvas;
    int step                    = 1;
    switch (_rotation) {
        case 1:
            source += Last * CanvasSize + row;
            step = -CanvasSize;
            break;
        case 2:
            source += (Last - row) * CanvasSize + Last;
            step = -1;
            break;
        case 3:
            source += Last - row;
            step = CanvasSize;
            break;
        default:
            source += row * CanvasSize;
            break;
    }
    for (int index = 0; index < CanvasSize; ++index) {
        line[static_cast<std::size_t>(index)] = ordered(source[index * step]);
    }
}

void Renderer::readColumn(int column, CanvasLine& line) const
{
    constexpr int Last = CanvasSize - 1;
    for (int index = 0; index < CanvasSize; ++index) {
        int x = column;
        int y = index;
        if (_rotation == 1) {
            x = index;
            y = Last - column;
        } else if (_rotation == 2) {
            x = Last - column;
            y = Last - index;
        } else if (_rotation == 3) {
            x = Last - index;
            y = column;
        }
        line[static_cast<std::size_t>(index)] = ordered(_canvas[y * CanvasSize + x]);
    }
}

void Renderer::updateEdge(Edge edge, const CanvasLine& line)
{
    if (_known && line == _edges[edge]) {
        _changed[edge] = false;
        return;
    }
    _edges[edge] = line;
    CanvasLine colors;
    backgroundOf(line.data(), colors.data());
    PictureLine band;
    for (int index = 0; index < PictureSize; ++index) {
        band[static_cast<std::size_t>(index)] =
            ordered(colors[static_cast<std::size_t>((2 * index + 1) * CanvasSize / (2 * PictureSize))]);
    }
    _changed[edge] = !_known || band != _bands[edge];
    _bands[edge]   = band;
}

Renderer::Place Renderer::placeOf(int panel)
{
    constexpr int Before = SideWidth * 64 - 32;
    // Never negative.
    const int place = ((2 * (panel - Margin) + 1) * CanvasSize * 32 + Before * PictureSize) / PictureSize;
    return {static_cast<std::uint16_t>(place / 64), static_cast<std::uint8_t>(place % 64 / 2)};
}

// A point of the canvas, or around it: above and below only the background goes on.
std::uint16_t Renderer::wideColor(int x, int y) const
{
    const int row = std::clamp(y, 0, CanvasSize - 1);
    if (x < 0) {
        return ordered(_left[row * SideWidth + x + SideWidth]);
    }
    if (x >= CanvasSize) {
        return ordered(_right[row * SideWidth + x - CanvasSize]);
    }
    if (row != y) {
        return _edges[y < 0 ? Top : Bottom][static_cast<std::size_t>(x)];
    }
    return ordered(_canvas[y * CanvasSize + x]);
}

void Renderer::widenRow(int row, WideLine& wide) const
{
    constexpr int Last = CanvasSize - 1;
    std::array<std::uint32_t, WideSize> line;
    const int y = row - SideWidth;
    for (int index = 0; index < WideSize; ++index) {
        const int x                           = index - SideWidth;
        const std::uint16_t color             = _rotation == 0   ? wideColor(x, y)
                                                : _rotation == 1 ? wideColor(y, Last - x)
                                                : _rotation == 2 ? wideColor(Last - x, Last - y)
                                                                 : wideColor(Last - y, x);
        line[static_cast<std::size_t>(index)] = widen(color);
    }
    for (int index = 0; index < PanelSize; ++index) {
        const auto place                      = placeOf(index);
        const std::uint32_t first             = line[place.index];
        const std::uint32_t second            = place.weight == 0 ? first : line[place.index + 1U];
        wide[static_cast<std::size_t>(index)] = first == second ? first : blend(first, second, place.weight);
    }
}

void Renderer::widePanelRow(int row, std::uint16_t* pixels)
{
    const auto place = placeOf(row);
    const auto line  = [this](int index) -> const WideLine& {
        const auto kept = static_cast<std::size_t>(index & 1);
        if (_wide_rows[kept] != index) {
            _wide_rows[kept] = index;
            widenRow(index, _wide[kept]);
        }
        return _wide[kept];
    };
    const auto& upper = line(place.index);
    const auto& lower = place.weight == 0 ? upper : line(place.index + 1);
    const int inside  = _inside[static_cast<std::size_t>(row)];
    std::fill(pixels, pixels + PanelSize, std::uint16_t{0});
    for (int x = inside; x < PanelSize - inside; ++x) {
        const std::uint32_t first  = upper[static_cast<std::size_t>(x)];
        const std::uint32_t second = lower[static_cast<std::size_t>(x)];
        pixels[x]                  = ordered(narrow(first == second ? first : blend(first, second, place.weight)));
    }
}

void Renderer::beginWide(const std::uint16_t* canvas, const std::uint16_t* left, const std::uint16_t* right,
                         int rotation)
{
    _canvas   = canvas;
    _left     = left;
    _right    = right;
    _rotation = 0;
    _row      = 0;
    _wide_rows.fill(-1);
    // Those of the canvas, whatever the rotation.
    CanvasLine line;
    readRow(0, line);
    backgroundOf(line.data(), _edges[Top].data());
    readRow(CanvasSize - 1, line);
    backgroundOf(line.data(), _edges[Bottom].data());
    _rotation = rotation & 3;
    // Whatever comes next is sent whole.
    _known = false;
}

void Renderer::begin(const std::uint16_t* canvas, int rotation)
{
    _left     = nullptr;
    _canvas   = canvas;
    _rotation = rotation & 3;
    _row      = 0;
    _wide_rows.fill(-1);
    CanvasLine line;
    readRow(0, line);
    updateEdge(Top, line);
    readRow(CanvasSize - 1, line);
    updateEdge(Bottom, line);
    readColumn(0, line);
    updateEdge(Left, line);
    readColumn(CanvasSize - 1, line);
    updateEdge(Right, line);
    _known = true;
}

const Renderer::WideLine& Renderer::wideRow(int row)
{
    const auto kept = static_cast<std::size_t>(row & 1);
    auto& wide      = _wide[kept];
    if (_wide_rows[kept] == row) {
        return wide;
    }
    _wide_rows[kept] = row;
    CanvasLine line;
    readRow(row, line);
    for (int index = 0; index < PictureSize; ++index) {
        const auto place          = _places[static_cast<std::size_t>(index)];
        const std::uint16_t first = line[place.index];
        // The last one has no weight.
        const std::uint16_t second = place.weight == 0 ? first : line[place.index + 1U];
        wide[static_cast<std::size_t>(index)] =
            first == second ? widen(first) : blend(widen(first), widen(second), place.weight);
    }
    return wide;
}

void Renderer::pictureRow(int row, std::uint16_t* pixels)
{
    const auto place  = _places[static_cast<std::size_t>(row)];
    const auto& upper = wideRow(place.index);
    const auto& lower = place.weight == 0 ? upper : wideRow(place.index + 1);
    for (std::size_t index = 0; index < PictureSize; ++index) {
        const std::uint32_t first  = upper[index];
        const std::uint32_t second = lower[index];
        pixels[index]              = ordered(narrow(first == second ? first : blend(first, second, place.weight)));
    }
}

void Renderer::bandRow(int panelRow, const PictureLine& colors, std::uint16_t* pixels) const
{
    const int inside = _inside[static_cast<std::size_t>(panelRow)];
    std::fill(pixels, pixels + PanelSize, std::uint16_t{0});
    for (int x = inside; x < PanelSize - inside; ++x) {
        pixels[x] = colors[static_cast<std::size_t>(std::clamp(x - Margin, 0, PictureSize - 1))];
    }
}

bool Renderer::next(std::uint16_t* pixels, Strip& strip)
{
    constexpr int PictureEnd = Margin + PictureSize;
    if (_left != nullptr) {
        if (_row >= PanelSize) {
            return false;
        }
        strip = {0, _row, PanelSize, std::min(StripRows, PanelSize - _row)};
        for (int row = 0; row < strip.height; ++row) {
            widePanelRow(_row + row, pixels + row * PanelSize);
        }
        _row += strip.height;
        return true;
    }
    if (_row == 0 && !_changed[Top]) {
        _row = Margin;
    }
    if (_row == PictureEnd && !_changed[Bottom]) {
        _row = PanelSize;
    }
    if (_row >= PanelSize) {
        return false;
    }
    if (_row < Margin || _row >= PictureEnd) {
        const bool top   = _row < Margin;
        strip            = {0, _row, PanelSize, std::min(StripRows, (top ? Margin : PanelSize) - _row)};
        const auto& band = _bands[top ? Top : Bottom];
        for (int row = 0; row < strip.height; ++row) {
            bandRow(_row + row, band, pixels + row * PanelSize);
        }
    } else {
        const bool sides = _changed[Left] || _changed[Right];
        strip            = {sides ? 0 : Margin, _row, sides ? PanelSize : PictureSize, StripRows};
        for (int row = 0; row < StripRows; ++row) {
            const int in_picture = _row + row - Margin;
            if (!sides) {
                pictureRow(in_picture, pixels + row * PictureSize);
                continue;
            }
            auto* line       = pixels + row * PanelSize;
            const int inside = _inside[static_cast<std::size_t>(_row + row)];
            const auto place = static_cast<std::size_t>(in_picture);
            std::fill(line, line + inside, std::uint16_t{0});
            std::fill(line + inside, line + Margin, _bands[Left][place]);
            pictureRow(in_picture, line + Margin);
            std::fill(line + Margin + PictureSize, line + PanelSize - inside, _bands[Right][place]);
            std::fill(line + PanelSize - inside, line + PanelSize, std::uint16_t{0});
        }
    }
    _row += strip.height;
    return true;
}

}  // namespace round_screen
