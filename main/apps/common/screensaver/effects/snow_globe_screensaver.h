/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "../screensaver.h"
#include "snow_globe.h"

#include <apps/common/gfx/canvas.h>
#include <apps/common/motion/motion_sensor.h>

namespace screensaver {

// A small village in a glass ball. Shaking the device makes it snow.
class SnowGlobeScreensaver final : public Screensaver {
public:
    void init(int width, int height, std::uint32_t now) override;
    bool update(std::uint32_t now) override;
    void draw(gfx::Canvas& canvas) const override;

private:
    void drawHill(gfx::Canvas& canvas, bool far) const;
    void drawTree(gfx::Canvas& canvas, int x, int height) const;
    void drawHouse(gfx::Canvas& canvas, int x) const;
    void drawBase(gfx::Canvas& canvas) const;

    snow_globe::SnowGlobe _globe;
    motion::MotionSensor _sensor;
    std::uint32_t _last_frame = 0;
    int _center_x             = 120;
    bool _night               = false;
};

}  // namespace screensaver
