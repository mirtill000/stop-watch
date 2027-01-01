/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sea_rules.h"

#include <apps/common/gfx/canvas.h>
#include <apps/common/duo_game/duo_game.h>
#include <string>

namespace sea_battle {

inline constexpr duo::Theme Theme = {
    .background = 0xC6E6F2,
    .surface    = 0xF4FBFE,
    .text       = 0x1F5570,
    .secondary  = 0x5C8FA8,
    .accent     = 0x5AA9CE,
};

class SeaGame : public duo::DuoGame {
public:
    void start(const duo::Round& round, std::uint32_t now) override;
    void step(const duo::Controls& controls, duo::Line& line) override;
    void receive(const duo::Message& message, duo::Line& line) override;
    void draw(gfx::Canvas& canvas) override;
    void drawHint(gfx::Canvas& canvas, float seconds) override;
    std::string hint() const override
    {
        return "Slide to aim, then Fire";
    }
    bool over() const override
    {
        return _rules.over() && _show_for <= 0.0F;
    }
    duo::Outcome outcome() const override
    {
        return _rules.won() ? duo::Outcome::Won : duo::Outcome::Lost;
    }
    std::string result() const override
    {
        return std::to_string(_rules.sunkByMe()) + " : " + std::to_string(_rules.lostShips());
    }

private:
    enum class Stage : std::uint8_t {
        // The player looks for a fleet that is good.
        Placing,
        Placed,
        Fighting,
    };

    void place(const duo::Controls& controls, duo::Line& line);
    void fire(duo::Line& line);
    void aim(const duo::Controls& controls, duo::Line& line);
    void begin();
    void moveAim(int change);
    void point(int x, int y);
    bool isFree(int cell) const;
    int nearestTo(float x, float y) const;
    void show(const Answer& answer, bool mine);
    void drawSea(gfx::Canvas& canvas, bool mine) const;
    void drawShip(gfx::Canvas& canvas, const Ship& ship, bool sunk) const;
    void drawMark(gfx::Canvas& canvas, int cell, Mark mark, bool on_ship) const;
    void drawFleets(gfx::Canvas& canvas) const;
    void drawAim(gfx::Canvas& canvas) const;

    Rules _rules;
    Stage _stage      = Stage::Placing;
    bool _first       = false;
    bool _peer_placed = false;
    int _aim          = Side / 2 * Side + Side / 2;
    // Something is chosen for the next shot.
    bool _aimed = false;
    // A finger is on the glass, and looks for a square or presses the button.
    bool _finger_down = false;
    bool _pointing    = false;
    bool _on_button   = false;
    // The last shot is looked at before the turn changes.
    float _show_for  = 0.0F;
    bool _shown_mine = false;
    Answer _shown;
    std::string _news;
    float _time = 0.0F;
};

}  // namespace sea_battle
