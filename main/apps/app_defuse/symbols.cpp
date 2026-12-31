/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "symbols.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/fill_polygon.h>
#include <apps/common/gfx/polygon.h>
#include <cmath>
#include <initializer_list>

namespace {

constexpr float Pi = 3.14159265F;

// Draws in a square from -14 to 14, of any size.
class Pen {
public:
    Pen(gfx::Canvas& canvas, float x, float y, float size) : _canvas(canvas), _x(x), _y(y), _scale(size / 28.0F)
    {
    }

    void dot(float x, float y, float radius, std::uint32_t color)
    {
        _canvas.fillDot(_x + x * _scale, _y + y * _scale, radius * _scale, color);
    }
    void shape(std::initializer_list<gfx::Point> points, std::uint32_t color)
    {
        gfx::Polygon polygon;
        for (const auto& point : points) {
            polygon.add(place(point));
        }
        gfx::fillPolygon(_canvas, polygon, color);
    }
    void box(float left, float top, float right, float bottom, std::uint32_t color)
    {
        shape({{left, top}, {right, top}, {right, bottom}, {left, bottom}}, color);
    }
    // Clockwise from the right side, in degrees.
    void oval(float x, float y, float across, float down, float from, float to, std::uint32_t color)
    {
        constexpr int Corners = 24;
        gfx::Polygon polygon;
        for (int corner = 0; corner <= Corners; ++corner) {
            const float angle = (from + (to - from) * static_cast<float>(corner) / Corners) * Pi / 180.0F;
            polygon.add(place({x + std::cos(angle) * across, y + std::sin(angle) * down}));
        }
        gfx::fillPolygon(_canvas, polygon, color);
    }
    void star(float outer, float inner, std::uint32_t color)
    {
        gfx::Polygon polygon;
        for (int corner = 0; corner < 10; ++corner) {
            const float angle  = static_cast<float>(corner) * Pi / 5.0F;
            const float radius = corner % 2 == 0 ? outer : inner;
            polygon.add(place({std::sin(angle) * radius, 1.0F - std::cos(angle) * radius}));
        }
        gfx::fillPolygon(_canvas, polygon, color);
    }
    void ray(float degrees, float near, float far, float half, std::uint32_t color)
    {
        const float sine   = std::sin(degrees * Pi / 180.0F);
        const float cosine = std::cos(degrees * Pi / 180.0F);
        const auto at      = [sine, cosine](float along, float aside) {
            return gfx::Point{sine * along + cosine * aside, sine * aside - cosine * along};
        };
        shape({at(near, -half), at(far, -half), at(far, half), at(near, half)}, color);
    }

private:
    gfx::Point place(gfx::Point point) const
    {
        return {_x + point.x * _scale, _y + point.y * _scale};
    }

    gfx::Canvas& _canvas;
    const float _x;
    const float _y;
    const float _scale;
};

}  // namespace

namespace defuse {

std::uint32_t colorOf(Color color)
{
    constexpr std::uint32_t Colors[] = {0xE4584F, 0x4F86DB, 0xF4BE3A, 0x5DB36B, 0xFFFFFF};
    return Colors[static_cast<int>(color)];
}

// Each one has a name that everybody would use, because it has to be told aloud: the same twelve things on every
// device.
void drawSymbol(gfx::Canvas& canvas, Symbol symbol, float x, float y, float size, std::uint32_t color,
                std::uint32_t background)
{
    Pen pen(canvas, x, y, size);
    switch (symbol) {
        case Symbol::Star:
            pen.star(14.5F, 6.4F, color);
            break;
        case Symbol::Moon:
            pen.dot(-1.0F, 0.0F, 13.0F, color);
            pen.dot(6.0F, -4.0F, 10.5F, background);
            break;
        case Symbol::Heart:
            pen.dot(-6.0F, -4.5F, 7.2F, color);
            pen.dot(6.0F, -4.5F, 7.2F, color);
            pen.shape({{-11.7F, 0.0F}, {-6.0F, -5.0F}, {0.0F, -4.0F}, {6.0F, -5.0F}, {11.7F, 0.0F}, {0.0F, 13.0F}},
                      color);
            break;
        case Symbol::Sun:
            pen.dot(0.0F, 0.0F, 7.0F, color);
            for (int index = 0; index < 8; ++index) {
                pen.ray(static_cast<float>(index) * 45.0F, 9.3F, 14.0F, 1.5F, color);
            }
            break;
        case Symbol::Fish:
            pen.oval(-3.0F, 0.0F, 10.5F, 7.5F, 0.0F, 345.0F, color);
            pen.shape({{4.0F, 0.0F}, {13.5F, -8.0F}, {11.0F, 0.0F}, {13.5F, 8.0F}}, color);
            pen.dot(-8.0F, -1.5F, 1.7F, background);
            break;
        case Symbol::House:
            pen.shape({{0.0F, -13.0F}, {14.0F, 0.0F}, {-14.0F, 0.0F}}, color);
            pen.box(-9.5F, -1.0F, 9.5F, 12.5F, color);
            pen.box(-2.7F, 4.0F, 2.7F, 12.5F, background);
            break;
        case Symbol::Drop:
            pen.dot(0.0F, 4.5F, 8.7F, color);
            pen.shape({{0.0F, -14.0F}, {7.9F, 1.0F}, {-7.9F, 1.0F}}, color);
            break;
        case Symbol::Bolt:
            pen.shape({{5.0F, -14.0F}, {-9.0F, 2.5F}, {-1.0F, 2.5F}, {-5.0F, 14.0F}, {9.0F, -3.0F}, {1.0F, -3.0F}},
                      color);
            break;
        case Symbol::Key:
            pen.dot(-7.0F, 0.0F, 7.0F, color);
            pen.dot(-7.0F, 0.0F, 3.0F, background);
            pen.box(-0.5F, -2.0F, 14.0F, 2.0F, color);
            pen.box(5.5F, 0.0F, 8.5F, 7.0F, color);
            pen.box(11.0F, 0.0F, 14.0F, 7.0F, color);
            break;
        case Symbol::Tree:
            pen.shape({{0.0F, -14.0F}, {9.0F, -2.0F}, {-9.0F, -2.0F}}, color);
            pen.shape({{0.0F, -7.0F}, {12.0F, 8.0F}, {-12.0F, 8.0F}}, color);
            pen.box(-2.4F, 7.0F, 2.4F, 14.0F, color);
            break;
        case Symbol::Cup:
            pen.dot(7.5F, -2.5F, 6.0F, color);
            pen.dot(7.5F, -2.5F, 3.0F, background);
            pen.shape({{-11.5F, -9.5F}, {7.5F, -9.5F}, {7.0F, 2.0F}, {3.5F, 8.0F}, {-7.5F, 8.0F}, {-11.0F, 2.0F}},
                      color);
            pen.box(-13.0F, 10.0F, 9.0F, 13.0F, color);
            break;
        case Symbol::Umbrella:
            pen.oval(0.0F, 1.0F, 14.0F, 14.0F, 180.0F, 360.0F, color);
            for (const float middle : {-9.3F, 0.0F, 9.3F}) {
                pen.oval(middle, 1.2F, 4.4F, 3.0F, 180.0F, 360.0F, background);
            }
            // Its handle, with a hook.
            pen.oval(-2.6F, 9.5F, 4.0F, 4.3F, 0.0F, 180.0F, color);
            pen.oval(-2.6F, 9.3F, 1.4F, 1.7F, 0.0F, 180.0F, background);
            pen.box(-1.3F, -4.0F, 1.4F, 10.0F, color);
            break;
    }
}

}  // namespace defuse
