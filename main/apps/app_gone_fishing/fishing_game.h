/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "fishing_rules.h"

#include <apps/common/gfx/canvas.h>
#include <apps/common/motion_game/motion_game.h>
#include <apps/common/particles/particles.h>
#include <cstdint>
#include <string>

namespace gone_fishing {

inline constexpr motion_game::Theme Theme = {
    .background = 0xBFE3E0,
    .surface    = 0xF5FBFC,
    .text       = 0x2F5D66,
    .secondary  = 0x5D8F95,
    .accent     = 0x6DB5B3,
};

// The lake from the pier. The album of the fish is beside the title.
class FishingGame : public motion_game::MotionGame {
public:
    FishingGame();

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
    int titlePages() const override
    {
        return 2;
    }
    void drawTitlePage(gfx::Canvas& canvas, int page) override;
    void save() override;

private:
    struct Place {
        float x = 0.0F;
        float y = 0.0F;
        // Smaller far away.
        float size = 1.0F;
    };

    Place placeAt(float distance) const;
    void showEvents(std::uint8_t events);
    void drawLake(gfx::Canvas& canvas) const;
    void drawLine(gfx::Canvas& canvas) const;
    void drawTension(gfx::Canvas& canvas) const;
    void drawMessage(gfx::Canvas& canvas) const;
    void drawCatch(gfx::Canvas& canvas) const;
    void drawTop(gfx::Canvas& canvas) const;

    Rules _rules;
    Album _album;
    bool _album_changed = false;
    // The last catch is the first of its kind, or the largest.
    bool _new_fish      = false;
    bool _new_size      = false;
    float _time         = 0.0F;
    float _nibble       = 0.0F;
    float _reel_pause   = 0.0F;
    float _splash_pause = 0.0F;
    // The rod goes forward when casting and back when pulling.
    float _swing = 0.0F;
    // The line swings to a side with the fish.
    float _sway = 0.0F;
    particles::Particles<40> _drops;
};

}  // namespace gone_fishing
