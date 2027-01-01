/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "smooth_shapes.h"

#include "canvas_pixels.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/fill_row.h>
#include <array>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace {

// As in the library: nearly nothing is nothing, and nearly everything is everything.
constexpr float LeastCover = 1.0F / 32.0F;
constexpr float FullCover  = 1.0F - LeastCover;

template <typename Pixel>
class Brush {
public:
    Brush(gfx::Canvas& canvas, std::uint32_t color)
        : _pixels(canvas),
          _red(color >> 16U & 0xFFU),
          _green(color >> 8U & 0xFFU),
          _blue(color & 0xFFU),
          _full(static_cast<std::uint8_t>(_red), static_cast<std::uint8_t>(_green), static_cast<std::uint8_t>(_blue))
    {
        std::int32_t x      = 0;
        std::int32_t y      = 0;
        std::int32_t width  = 0;
        std::int32_t height = 0;
        canvas.pixels().getClipRect(&x, &y, &width, &height);
        left   = std::max<int>(_pixels.first, x);
        top    = std::max<int>(_pixels.first, y);
        right  = std::min<int>(_pixels.last_x, x + width - 1);
        bottom = std::min<int>(_pixels.last_y, y + height - 1);
    }

    // Within the clip rectangle.
    void mix(Pixel& pixel, float cover) const
    {
        const auto alpha          = static_cast<std::uint32_t>(cover * 255.0F);
        const std::uint32_t under = 256U - alpha;
        const std::uint32_t over  = 1U + alpha;
        pixel.set(static_cast<std::uint8_t>((_red * over + pixel.R8() * under) >> 8U),
                  static_cast<std::uint8_t>((_green * over + pixel.G8() * under) >> 8U),
                  static_cast<std::uint8_t>((_blue * over + pixel.B8() * under) >> 8U));
    }
    void mixAt(int x, int y, float cover) const
    {
        if (x >= left && x <= right && y >= top && y <= bottom) {
            mix(_pixels.row(y)[x], cover);
        }
    }
    void line(int from, int to, int y) const
    {
        from = std::max(from, left);
        to   = std::min(to, right);
        if (from <= to && y >= top && y <= bottom) {
            auto* const row = _pixels.row(y);
            fillPixels(row + from, to - from + 1);
        }
    }
    void fillPixels(Pixel* to, int count) const
    {
        static_assert(sizeof(Pixel) == sizeof(std::uint16_t));
        gfx::fillRow(reinterpret_cast<std::uint16_t*>(to), count, _full.raw);
    }
    // A row of pixels, all with the same alpha. What is below is often flat: the same answer is not counted again.
    void mixPixels(Pixel* to, int count, std::uint32_t alpha) const
    {
        const std::uint32_t under = 256U - alpha;
        const std::uint32_t red   = _red * (1U + alpha);
        const std::uint32_t green = _green * (1U + alpha);
        const std::uint32_t blue  = _blue * (1U + alpha);
        for (const Pixel* const end = to + count; to < end;) {
            const auto below = to->raw;
            to->set(static_cast<std::uint8_t>((red + to->R8() * under) >> 8U),
                    static_cast<std::uint8_t>((green + to->G8() * under) >> 8U),
                    static_cast<std::uint8_t>((blue + to->B8() * under) >> 8U));
            const Pixel mixed = *to++;
            while (to < end && to->raw == below) {
                *to++ = mixed;
            }
        }
    }
    Pixel* row(int y) const
    {
        return _pixels.row(y);
    }

    int left   = 0;
    int top    = 0;
    int right  = -1;
    int bottom = -1;

private:
    gfx::CanvasPixels<Pixel> _pixels;
    std::uint32_t _red;
    std::uint32_t _green;
    std::uint32_t _blue;
    Pixel _full;
};

template <typename Pixel>
void fillRoundRectWith(const Brush<Pixel>& brush, int x, int y, int width, int height, int radius)
{
    if (x > brush.right || y > brush.bottom || x + width < brush.left || y + height < brush.top) {
        return;
    }
    radius         = std::min({radius, width / 2, height / 2});
    const int last = x + width - 1;
    // All of it can be seen: nothing to check at each pixel.
    const bool inside = x > brush.left && last < brush.right && y > brush.top && y + height <= brush.bottom;
    for (int row = std::max(y + radius, brush.top); row <= std::min(y + height - radius - 1, brush.bottom); ++row) {
        brush.line(x, last, row);
    }
    const int inner = radius * radius;
    const int whole = radius + 1;
    const int outer = whole * whole;
    int start       = 0;
    for (int up = 1; up <= radius; ++up) {
        const int above = y + radius - up;
        const int below = y + height - 1 - radius + up;
        int across      = start;
        for (; across < whole; ++across) {
            const int square = (whole - across) * (whole - across) + up * up;
            if (square <= inner) {
                break;
            }
            if (square >= outer) {
                continue;
            }
            const float cover = static_cast<float>(whole) - std::sqrt(static_cast<float>(square));
            if (cover > FullCover) {
                break;
            }
            start = across;
            if (cover < LeastCover) {
                continue;
            }
            const int near = x + across - 1;
            const int far  = last - across + 1;
            if (inside) {
                brush.mix(brush.row(above)[near], cover);
                brush.mix(brush.row(above)[far], cover);
                brush.mix(brush.row(below)[far], cover);
                brush.mix(brush.row(below)[near], cover);
                continue;
            }
            brush.mixAt(near, above, cover);
            brush.mixAt(far, above, cover);
            brush.mixAt(far, below, cover);
            brush.mixAt(near, below, cover);
        }
        brush.line(x + across - 1, last - across + 1, above);
        brush.line(x + across - 1, last - across + 1, below);
    }
}

template <typename Pixel>
void drawWedgeWith(const Brush<Pixel>& brush, float ax, float ay, float bx, float by, float start, float end)
{
    if (start < 0.0F || end < 0.0F) {
        return;
    }
    if (std::abs(ax - bx) < 0.01F && std::abs(ay - by) < 0.01F) {
        bx += 0.01F;
    }
    const int left   = std::max(brush.left, static_cast<int>(std::floor(std::min(ax - start, bx - end))));
    const int right  = std::min(brush.right, static_cast<int>(std::ceil(std::max(ax + start, bx + end))));
    const int top    = std::max(brush.top, static_cast<int>(std::floor(std::min(ay - start, by - end))));
    const int bottom = std::min(brush.bottom, static_cast<int>(std::ceil(std::max(ay + start, by + end))));
    if (left > right || top > bottom) {
        return;
    }
    const float across  = bx - ax;
    const float down    = by - ay;
    const float inverse = 1.0F / (across * across + down * down);
    const float length  = std::sqrt(inverse);
    const float change  = start - end;
    const float reach   = start + 0.5F;
    // What is surely full, or surely empty, does not need a square root.
    const float widest = std::max(reach, reach - change);
    // The part of each row that the line can touch: between the two sides of its stripe.
    const bool sloped    = std::abs(down) > 0.01F;
    const float slope    = sloped ? across / down : 0.0F;
    const float halfWide = sloped ? widest * std::sqrt(1.0F + slope * slope) + 1.0F : 0.0F;
    // A dot: of each row only what is in the circle.
    const bool dot = std::abs(across) < 0.02F && std::abs(down) < 0.02F;
    for (int y = top; y <= bottom; ++y) {
        int from       = left;
        int to         = right;
        const float dy = static_cast<float>(y) - ay;
        if (sloped) {
            const float middle = ax + dy * slope;
            from               = std::max(from, static_cast<int>(std::floor(middle - halfWide)));
            to                 = std::min(to, static_cast<int>(std::ceil(middle + halfWide)));
        } else if (dot) {
            const float half = std::sqrt(std::max(0.0F, widest * widest - dy * dy)) + 1.0F;
            from             = std::max(from, static_cast<int>(std::floor(ax - half)));
            to               = std::min(to, static_cast<int>(std::ceil(bx + half)));
        }
        auto* const row = brush.row(y);
        // How much of a pixel is inside: full from 1.
        const auto coverAt = [&](int x) {
            const float dx    = static_cast<float>(x) - ax;
            const float along = (dx * across + dy * down) * inverse;
            if (along >= 0.0F && along <= 1.0F) {
                // Beside the line: the distance needs no square root.
                const float cover = reach - along * change - std::abs(dx * down - dy * across) * length;
                return cover <= LeastCover ? 0.0F : (cover > FullCover ? 1.0F : cover);
            }
            const float aside_x = along < 0.0F ? dx : dx - across;
            const float aside_y = along < 0.0F ? dy : dy - down;
            const float square  = aside_x * aside_x + aside_y * aside_y;
            const float most    = along < 0.0F ? reach : reach - change;
            const float empty   = most - LeastCover;
            if (empty <= 0.0F || square >= empty * empty) {
                return 0.0F;
            }
            const float full = most - FullCover;
            return full > 0.0F && square < full * full ? 1.0F : std::min(most - std::sqrt(square), FullCover);
        };
        // From both sides up to what is full: a line as wide at both ends has no holes, and the rest is not calculated.
        bool inside = false;
        int x       = from;
        for (; x <= to; ++x) {
            const float cover = coverAt(x);
            if (cover == 1.0F) {
                break;
            }
            if (cover > 0.0F) {
                inside = true;
                brush.mix(row[x], cover);
            } else if (inside) {
                x = to + 1;
            }
        }
        for (; to > x; --to) {
            const float cover = coverAt(to);
            if (cover == 1.0F) {
                break;
            }
            if (cover > 0.0F) {
                brush.mix(row[to], cover);
            }
        }
        if (change == 0.0F) {
            brush.fillPixels(row + x, to - x + 1);
            continue;
        }
        // With two different ends the edge can come back in the middle.
        for (; x <= to; ++x) {
            const float cover = coverAt(x);
            if (cover == 1.0F) {
                brush.fillPixels(row + x, 1);
            } else if (cover > 0.0F) {
                brush.mix(row[x], cover);
            }
        }
    }
}

template <typename Pixel>
void fillRectWith(const Brush<Pixel>& brush, int x, int y, int width, int height)
{
    const int from  = std::max(x, brush.left);
    const int count = std::min(x + width - 1, brush.right) - from + 1;
    const int last  = std::min(y + height - 1, brush.bottom);
    for (int row = std::max(y, brush.top); row <= last; ++row) {
        brush.fillPixels(brush.row(row) + from, count);
    }
}

// One side of a triangle, row by row, with the steps of the library.
struct TriangleSide {
    TriangleSide(int from_x, int from_y, int to_x, int to_y, bool left)
        : place(from_x), _across(std::abs(to_x - from_x)), _down(to_y - from_y), _step(to_x < from_x ? -1 : 1)
    {
        const bool outwards = left ? _step < 0 : _step > 0;
        _rest               = (std::max(_across, _down) >> 1) + (outwards ? std::min(_across, _down) : _across);
    }
    // Up to this place, if any.
    void next(const int* end)
    {
        _rest -= _across;
        if (_rest >= 0) {
            return;
        }
        // A flat side goes many pixels across in each row.
        int steps = -_rest <= _down ? 1 : (_down - 1 - _rest) / _down;
        if (end != nullptr) {
            const int left = (*end - place) * _step;
            steps          = left > 0 ? std::min(steps, left) : steps;
        }
        _rest += steps * _down;
        place += steps * _step;
    }

    int place;

private:
    int _across;
    int _down;
    int _step;
    int _rest = 0;
};

// Not with all the corners on one line.
template <typename Pixel>
void fillTriangleWith(const Brush<Pixel>& brush, int x0, int y0, int x1, int y1, int x2, int y2)
{
    const bool change = (x1 - x0) * (y2 - y0) > (x2 - x0) * (y1 - y0);
    TriangleSide left(x0, y0, change ? x2 : x1, change ? y2 : y1, true);
    TriangleSide right(x0, y0, change ? x1 : x2, change ? y1 : y2, false);
    for (; y0 < y1; ++y0) {
        left.next(nullptr);
        right.next(nullptr);
        brush.line(left.place, right.place, y0);
    }
    (change ? right : left) = TriangleSide(x1, y1, x2, y2, !change);
    for (; y0 <= y2; ++y0) {
        left.next(&x2);
        right.next(&x2);
        brush.line(left.place, right.place, y0);
    }
}

// The places of a row where all of some lines are above a value, or below it.
struct Stretch {
    float first = -10000.0F;
    float last  = 10000.0F;

    // Where slope * place + rest is at least zero.
    void keep(float slope, float rest)
    {
        if (std::abs(slope) < 0.00001F) {
            if (rest < 0.0F) {
                last = first - 1.0F;
            }
        } else if (slope > 0.0F) {
            first = std::max(first, -rest / slope);
        } else {
            last = std::min(last, -rest / slope);
        }
    }
};

// The two ends of an arc, as lines through the center.
class ArcEnds {
public:
    ArcEnds(float start, float end)
    {
        constexpr float Radians = 3.14159265F / 180.0F;
        const float sweep       = end - start;
        const float turn        = sweep < 0.0F ? sweep + 360.0F : sweep;
        const float middle      = (start + turn / 2.0F) * Radians;
        _whole                  = std::abs(sweep) >= 360.0F;
        _wide                   = turn > 180.0F;
        _lines                  = {{{-std::sin(start * Radians), std::cos(start * Radians)},
                                    {std::sin(end * Radians), -std::cos(end * Radians)},
                                    // The others go on beyond the center: on that side they say nothing.
                                    {std::cos(middle), std::sin(middle)}}};
    }

    void startRow(float down)
    {
        for (std::size_t index = 0; index < _lines.size(); ++index) {
            _rests[index] = _lines[index].down * down + 0.5F;
        }
        _sure  = {};
        _maybe = {};
        for (std::size_t index = 0; index < _lines.size() && !_whole; ++index) {
            if (_wide) {
                // The part that is missing, and its edges.
                _sure.keep(-_lines[index].across, 1.0F - _rests[index]);
            } else {
                _sure.keep(_lines[index].across, _rests[index] - 1.0F);
                _maybe.keep(_lines[index].across, _rests[index]);
            }
        }
    }
    // Out of it there is nothing in this row.
    const Stretch& maybe() const
    {
        return _maybe;
    }
    // Up to where it is surely full from this place on, or something before it.
    float fullUntil(float across) const
    {
        if (_wide && !_whole) {
            return _sure.last < _sure.first || across > _sure.last ? 10000.0F : _sure.first;
        }
        return across >= _sure.first ? _sure.last : across - 1.0F;
    }
    float cover(float across) const
    {
        if (_whole) {
            return 1.0F;
        }
        const auto at = [&](std::size_t index) { return _lines[index].across * across + _rests[index]; };
        return _wide ? std::max({at(0), at(1), at(2)}) : std::min({at(0), at(1), at(2)});
    }

private:
    struct Line {
        float across;
        float down;
    };
    std::array<Line, 3> _lines{};
    std::array<float, 3> _rests{};
    Stretch _sure;
    Stretch _maybe;
    bool _whole = false;
    bool _wide  = false;
};

// The radii are those of the edges, where half of a pixel is covered.
template <typename Pixel>
void fillArcWith(const Brush<Pixel>& brush, float x, float y, float outer, float inner, float start, float end)
{
    ArcEnds ends(start, end);
    const float reach  = outer + 0.5F;
    const float hollow = inner - 0.5F;
    // Half of a row within a radius.
    const auto half = [](float radius, float down) {
        const float space = radius > 0.0F ? radius * radius - down * down : 0.0F;
        return space > 0.0F ? std::sqrt(space) : 0.0F;
    };
    const int top    = std::max(brush.top, static_cast<int>(std::ceil(y - reach)));
    const int bottom = std::min(brush.bottom, static_cast<int>(std::floor(y + reach)));
    for (int row = top; row <= bottom; ++row) {
        const float dy = static_cast<float>(row) - y;
        ends.startRow(dy);
        const float wide      = half(reach, dy);
        const float skip      = half(hollow, dy);
        const float full_from = half(inner + 0.5F, dy);
        const float full_to   = half(outer - 0.5F, dy);
        auto* const line      = brush.row(row);
        const auto part       = [&](float from, float to, float full_first, float full_last) {
            from           = std::max(from, ends.maybe().first);
            to             = std::min(to, ends.maybe().last);
            const int last = std::min(brush.right, static_cast<int>(std::floor(x + to)));
            for (int at = std::max(brush.left, static_cast<int>(std::ceil(x + from))); at <= last; ++at) {
                const float dx = static_cast<float>(at) - x;
                if (dx >= full_first && dx <= full_last) {
                    const float until = std::min(full_last, ends.fullUntil(dx));
                    if (const int stop = std::min(last, static_cast<int>(std::floor(x + until))); stop >= at) {
                        brush.fillPixels(line + at, stop - at + 1);
                        at = stop;
                        continue;
                    }
                }
                const float away  = std::sqrt(dx * dx + dy * dy);
                const float cover = std::min({ends.cover(dx), reach - away, away - hollow});
                if (cover >= FullCover) {
                    brush.fillPixels(line + at, 1);
                } else if (cover >= LeastCover) {
                    brush.mix(line[at], cover);
                }
            }
        };
        if (skip >= 1.0F) {
            part(-wide, -skip, -full_to, -full_from);
            part(skip, wide, full_from, full_to);
        } else if (full_from > 0.0F) {
            part(-wide, -0.001F, -full_to, -full_from);
            part(0.0F, wide, full_from, full_to);
        } else {
            part(-wide, wide, -full_to, full_to);
        }
    }
}

template <typename Draw>
void with(gfx::Canvas& canvas, std::uint32_t color, const Draw& draw)
{
    if (canvas.getBuffer() == nullptr) {
        return;
    }
    // The display of the device swaps the bytes, the simulator does not.
    if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
        draw(Brush<lgfx::rgb565_t>(canvas, color));
    } else {
        draw(Brush<lgfx::swap565_t>(canvas, color));
    }
}

}  // namespace

namespace gfx::smooth {

void fillRoundRect(Canvas& canvas, int x, int y, int width, int height, int radius, std::uint32_t color)
{
    if (width <= 0 || height <= 0) {
        return;
    }
    with(canvas, color, [&](const auto& brush) { fillRoundRectWith(brush, x, y, width, height, std::max(0, radius)); });
}

void fillRect(Canvas& canvas, int x, int y, int width, int height, std::uint32_t color)
{
    if (width < 0) {
        x += width;
        width = -width;
    }
    if (height < 0) {
        y += height;
        height = -height;
    }
    with(canvas, color, [&](const auto& brush) { fillRectWith(brush, x, y, width, height); });
}

void fillRectAlpha(Canvas& canvas, int x, int y, int width, int height, std::uint8_t alpha, std::uint32_t color)
{
    with(canvas, color, [&](const auto& brush) {
        const int from  = std::max(x, brush.left);
        const int count = std::min(x + width - 1, brush.right) - from + 1;
        const int last  = std::min(y + height - 1, brush.bottom);
        for (int row = std::max(y, brush.top); row <= last; ++row) {
            brush.mixPixels(brush.row(row) + from, count, alpha);
        }
    });
}

void fillTriangle(Canvas& canvas, int x0, int y0, int x1, int y1, int x2, int y2, std::uint32_t color)
{
    if ((x1 - x0) * (y2 - y0) == (x2 - x0) * (y1 - y0)) {
        // A line.
        canvas.pixels().fillTriangle(x0, y0, x1, y1, x2, y2, color);
        return;
    }
    // From the highest one.
    if (y0 > y1) {
        std::swap(y0, y1);
        std::swap(x0, x1);
    }
    if (y1 > y2) {
        std::swap(y1, y2);
        std::swap(x1, x2);
    }
    if (y0 > y1) {
        std::swap(y0, y1);
        std::swap(x0, x1);
    }
    with(canvas, color, [&](const auto& brush) { fillTriangleWith(brush, x0, y0, x1, y1, x2, y2); });
}

void drawWedge(Canvas& canvas, float ax, float ay, float bx, float by, float start, float end, std::uint32_t color)
{
    with(canvas, color, [&](const auto& brush) { drawWedgeWith(brush, ax, ay, bx, by, start, end); });
}

void fillArc(Canvas& canvas, float x, float y, float outer, float inner, float start, float end, std::uint32_t color)
{
    if (outer <= 0.0F || start == end) {
        return;
    }
    with(canvas, color, [&](const auto& brush) { fillArcWith(brush, x, y, outer, inner, start, end); });
}

}  // namespace gfx::smooth
