/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "../screensaver.h"
#include "aquarium.h"
#include "aquarium_sky.h"

#include <apps/common/gfx/canvas.h>
#include <apps/common/motion/motion_sensor.h>

namespace screensaver {

// Fish in a glass box: the water stays level while the device turns, and splashes when it is moved.
class AquariumScreensaver final : public Screensaver {
public:
    void init(int width, int height, std::uint32_t now) override;
    bool update(std::uint32_t now) override;
    void draw(gfx::Canvas& canvas) const override;

private:
    struct Pixel {
        int x;
        int y;
    };

    Pixel at(float x, float y) const;
    void drawBand(gfx::Canvas& canvas, float (AquariumScreensaver::*edge)(float x) const, float away,
                  std::uint32_t color) const;
    float deep(float x) const;
    float sand(float x) const;
    void drawWeed(gfx::Canvas& canvas, float x, float height, std::uint32_t color) const;
    void drawFish(gfx::Canvas& canvas, const aquarium::Fish& fish) const;
    void drawCrab(gfx::Canvas& canvas) const;
    // With its surface and the drops above it.
    void drawWaterBody(gfx::Canvas& canvas) const;
    // Of the sun, down to the deep water.
    void drawRays(gfx::Canvas& canvas) const;
    // Sun, moon and stars.
    void drawSky(gfx::Canvas& canvas) const;
    // Darker at night.
    std::uint32_t lit(std::uint32_t color) const;
    void drawStar(gfx::Canvas& canvas, float x) const;

    aquarium::Aquarium _aquarium;
    aquarium::Sky _sky;
    std::uint32_t _sky_at = 0;
    motion::MotionSensor _sensor;
    std::uint32_t _last_frame = 0;
    float _center_x           = 0.0F;
    float _center_y           = 0.0F;
    // Of the angle of the world.
    float _sin = 0.0F;
    float _cos = 1.0F;
};

}  // namespace screensaver
