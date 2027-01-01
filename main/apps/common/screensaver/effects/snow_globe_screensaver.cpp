/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "snow_globe_screensaver.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/discs.h>
#include <apps/common/gfx/glass.h>
#include <apps/common/gfx/skyline.h>
#include <algorithm>
#include <apps/common/night/night.h>
#include <cmath>
#include <hal/hal.h>

namespace {

constexpr std::uint32_t FrameInterval = 33;

constexpr int CenterY = 120;
constexpr int Radius  = static_cast<int>(snow_globe::Radius);

constexpr std::uint32_t Ink    = 0x4A5A7D;
constexpr std::uint32_t White  = 0xFFFFFF;
constexpr std::uint32_t Wood   = 0xD9A273;
constexpr std::uint32_t Wall   = 0xF6B49B;
constexpr std::uint32_t Door   = 0xB5705F;
constexpr std::uint32_t Lamp   = 0xFFE38C;
constexpr std::uint32_t Trunk  = 0xA97C5E;
constexpr std::uint32_t Shadow = 0xD8E6F4;

struct Colors {
    std::uint32_t ring;
    std::uint32_t sky;
    std::uint32_t far;
    std::uint32_t snow;
    std::uint32_t tree;
    std::uint32_t flake;
};

constexpr Colors Day   = {0xFFFFFF, 0x8FBCE6, 0xBCD6EF, 0xFFFFFF, 0x6DB592, 0xFFFFFF};
constexpr Colors Night = {0x8FA3C8, 0x39507F, 0x5B75A3, 0xD5E1F2, 0x417F70, 0xF4F8FF};

}  // namespace

namespace screensaver {

void SnowGlobeScreensaver::init(int width, int, std::uint32_t now)
{
    _center_x   = width / 2;
    _last_frame = now;
    _globe      = snow_globe::SnowGlobe(GetHAL().randomU32());
    _night      = night::active();
    _sensor.start();
}

bool SnowGlobeScreensaver::update(std::uint32_t now)
{
    const auto elapsed = now - _last_frame;
    if (elapsed < FrameInterval) {
        return false;
    }
    _last_frame = now;
    _night      = night::active();

    snow_globe::Motion motion;
    // Without the sensor it still snows.
    if (_sensor.update()) {
        const auto& up    = _sensor.input().up();
        const auto& force = _sensor.sample().acceleration;
        motion.turn       = _sensor.input().turnRate();
        if (force.x != 0.0F || force.y != 0.0F || force.z != 0.0F) {
            motion.down  = {-up.x, -up.y};
            motion.force = std::sqrt(force.x * force.x + force.y * force.y + force.z * force.z);
        }
    }
    _globe.step(static_cast<float>(std::min(elapsed, std::uint32_t{100})) / 1000.0F, motion);
    return true;
}

// From its edge to the bottom of the glass.
void SnowGlobeScreensaver::drawHill(gfx::Canvas& canvas, bool far) const
{
    const auto color = far ? (_night ? Night : Day).far : (_night ? Night : Day).snow;
    gfx::Skyline tops{};
    gfx::Skyline bottoms{};
    for (int x = std::max(-Radius + 1, glass::First - _center_x); x < Radius && _center_x + x <= glass::Last; ++x) {
        const auto across = static_cast<float>(x);
        const auto column = static_cast<std::size_t>(_center_x + x - glass::First);
        const int bottom  = static_cast<int>(std::sqrt(static_cast<float>(Radius * Radius - x * x)) + 1.0F);
        const int top =
            static_cast<int>(far ? 56.0F - 18.0F * std::sin(across * 0.021F + 2.2F) - 8.0F * std::sin(across * 0.045F)
                                 : _globe.ground(across));
        if (top < bottom) {
            tops[column]    = static_cast<std::int16_t>(CenterY + std::max(top, -bottom));
            bottoms[column] = static_cast<std::int16_t>(CenterY + bottom);
        }
    }
    gfx::fillBetween(canvas, tops, bottoms, color);
}

void SnowGlobeScreensaver::drawTree(gfx::Canvas& canvas, int x, int height) const
{
    const auto& colors = _night ? Night : Day;
    const int foot     = CenterY + static_cast<int>(_globe.ground(static_cast<float>(x))) + 3;
    const int center   = _center_x + x;
    canvas.fillRect(center - 4, foot - height / 5, 8, height / 5, Trunk);
    for (int part = 0; part < 3; ++part) {
        const int base = foot - height / 5 - part * height / 5;
        const int half = height / 3 - part * height / 14;
        const int top  = base - height * 2 / 5;
        canvas.fillTriangle(center - half - 4, base + 3, center + half + 4, base + 3, center, top - 6, Ink);
        canvas.fillTriangle(center - half, base, center + half, base, center, top, colors.tree);
        // Snow on the tip of each part.
        const int cap = half * 2 / 5;
        canvas.fillTriangle(center - cap, top + (base - top) * 2 / 5, center + cap, top + (base - top) * 2 / 5, center,
                            top, colors.snow);
    }
}

void SnowGlobeScreensaver::drawHouse(gfx::Canvas& canvas, int x) const
{
    const auto& colors = _night ? Night : Day;
    const int foot     = CenterY + static_cast<int>(_globe.ground(static_cast<float>(x))) + 6;
    const int left     = _center_x + x - 37;
    const int wall     = foot - 53;
    // Chimney.
    canvas.fillSmoothRoundRect(left + 50, wall - 40, 17, 32, 3, Ink);
    canvas.fillRect(left + 53, wall - 37, 11, 26, Door);
    canvas.fillSmoothRoundRect(left + 48, wall - 43, 21, 8, 4, colors.snow);

    canvas.fillSmoothRoundRect(left, wall, 74, 56, 5, Ink);
    canvas.fillRect(left + 4, wall, 66, 52, Wall);
    // Roof with snow.
    canvas.fillTriangle(left - 13, wall + 6, left + 87, wall + 6, left + 37, wall - 43, Ink);
    canvas.fillTriangle(left - 6, wall + 2, left + 80, wall + 2, left + 37, wall - 38, colors.snow);
    canvas.fillTriangle(left + 11, wall + 2, left + 63, wall + 2, left + 37, wall - 21, _night ? colors.far : Shadow);
    // The lights are on in the evening.
    canvas.fillSmoothRoundRect(left + 11, wall + 14, 23, 23, 5, Ink);
    canvas.fillRect(left + 14, wall + 17, 17, 17, _night ? Lamp : 0xE6F3FA);
    canvas.fillRect(left + 21, wall + 17, 3, 17, Ink);
    canvas.fillRect(left + 14, wall + 24, 17, 3, Ink);
    canvas.fillSmoothRoundRect(left + 42, wall + 14, 21, 39, 6, Ink);
    canvas.fillSmoothRoundRect(left + 45, wall + 17, 15, 36, 5, Door);
}

// The glass of the device is that of the globe: its foot is a slice below.
void SnowGlobeScreensaver::drawBase(gfx::Canvas& canvas) const
{
    constexpr int Top = CenterY + 128;
    canvas.fillRect(glass::First, Top, glass::Size, glass::Last + 1 - Top, Ink);
    canvas.fillRect(glass::First, Top + 4, glass::Size, glass::Last + 1 - Top, Wood);
    canvas.fillSmoothRoundRect(_center_x - 40, Top + 12, 80, 15, 7, Lamp);
}

void SnowGlobeScreensaver::draw(gfx::Canvas& canvas) const
{
    const auto& colors = _night ? Night : Day;
    gfx::fillDiscs(canvas, glass::Middle, glass::Middle, Ink,
                   {{static_cast<float>(Radius) + 6.0F, colors.ring}, {static_cast<float>(Radius), colors.sky}});
    drawHill(canvas, true);
    drawTree(canvas, -112, 66);
    drawTree(canvas, -80, 98);
    drawTree(canvas, 98, 112);
    drawTree(canvas, -40, 60);
    drawHill(canvas, false);
    drawHouse(canvas, 24);
    for (const auto& flake : _globe.flakes()) {
        if (!flake.resting) {
            // They fall slowly: without whole coordinates.
            canvas.fillDot(glass::Middle + flake.place.x, glass::Middle + flake.place.y,
                           flake.size > 1.05F ? 3.2F : 2.2F, colors.flake);
        }
    }
    // A reflection on the glass.
    canvas.fillArc(_center_x, CenterY, Radius - 10, Radius - 17, 205.0F, 240.0F, White);
    drawBase(canvas);
}

}  // namespace screensaver
