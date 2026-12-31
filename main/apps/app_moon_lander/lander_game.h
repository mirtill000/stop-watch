/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "lander_rules.h"

#include <apps/common/gfx/canvas.h>
#include <apps/common/motion_game/motion_game.h>
#include <apps/common/particles/particles.h>
#include <cstdint>
#include <string>

namespace moon_lander {

inline constexpr motion_game::Theme Theme = {
    .background = 0xCBCEE9,
    .surface    = 0xF8F8FE,
    .text       = 0x3E4372,
    .secondary  = 0x7479AB,
    .accent     = 0x8D93CC,
};

// The moon is wider than the screen, that follows the lander.
class LanderGame : public motion_game::MotionGame {
public:
    void start() override;
    void step(const motion_game::Controls& controls) override;
    void draw(gfx::Canvas& canvas) override;
    void drawHint(gfx::Canvas& canvas, float seconds) override;
    bool over() const override
    {
        return _rules.phase() == Phase::Over;
    }
    int score() const override
    {
        return _rules.score();
    }
    std::string summary() const override;

private:
    void showEvents(std::uint8_t events);
    float viewGoal() const;
    void drawMoon(gfx::Canvas& canvas) const;
    void drawPads(gfx::Canvas& canvas) const;
    void drawTop(gfx::Canvas& canvas) const;
    void drawResult(gfx::Canvas& canvas) const;

    Rules _rules;
    float _time = 0.0F;
    // Left side of the screen on the moon.
    float _view         = 0.0F;
    float _engine_pause = 0.0F;
    float _alarm_pause  = 0.0F;
    // In the places of the moon.
    particles::Particles<56> _smoke;
};

}  // namespace moon_lander
