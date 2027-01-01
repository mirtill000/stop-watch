/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "sea_game.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/glass.h>
#include <algorithm>
#include <apps/common/audio/audio.h>
#include <apps/common/duo_game/feel.h>
#include <apps/common/motion_game/drawing.h>
#include <assets/assets.h>
#include <cmath>
#include <hal/hal.h>

using audio::EffectShape;
using motion_game::write;

namespace {

constexpr int Middle   = 120;
constexpr int CellSize = 30;
constexpr int SeaSize  = CellSize * sea_battle::Side;
constexpr int SeaX     = (240 - SeaSize) / 2;
constexpr int SeaY     = 4;
constexpr int TitleY   = -16;
constexpr int BottomY  = 238;
// The button under the sea. A finger that begins from here on is for it.
constexpr int FireX         = 62;
constexpr int FireY         = 223;
constexpr int FireWidth     = 116;
constexpr int FireHeight    = 38;
constexpr int FireFrom      = 219;
constexpr int FleetAside    = 136;
constexpr float LookSeconds = 1.3F;
constexpr float LastSeconds = 2.4F;

constexpr std::uint32_t Water  = 0x9FD3E8;
constexpr std::uint32_t Deep   = 0x86C3DD;
constexpr std::uint32_t Foam   = 0xE6F6FC;
constexpr std::uint32_t Hull   = 0x6B7FA6;
constexpr std::uint32_t Deck   = 0xF3EBD9;
constexpr std::uint32_t Flame  = 0xF07F5E;
constexpr std::uint32_t Wreck  = 0x8A93A8;
constexpr std::uint32_t Cursor = 0xFFC24A;
constexpr std::uint32_t White  = 0xFFFFFF;

// The kinds of messages.
constexpr std::uint8_t FleetReady = 1;
constexpr std::uint8_t ShotAt     = 2;
constexpr std::uint8_t AnswerTo   = 3;

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont ButtonFont{&font_noto_sans_semibold_20};

int centerX(int cell)
{
    return SeaX + cell % sea_battle::Side * CellSize + CellSize / 2;
}

int centerY(int cell)
{
    return SeaY + cell / sea_battle::Side * CellSize + CellSize / 2;
}

}  // namespace

namespace sea_battle {

void SeaGame::start(const duo::Round& round, std::uint32_t)
{
    *this  = SeaGame{};
    _first = round.first();
    _rules.deal(GetHAL().randomU32());
}

void SeaGame::begin()
{
    if (_stage == Stage::Placed && _peer_placed) {
        _stage = Stage::Fighting;
        _rules.begin(_first);
        _news.clear();
    }
}

void SeaGame::step(const duo::Controls& controls, duo::Line& line)
{
    _time += duo::StepSeconds;
    _show_for         = std::max(0.0F, _show_for - duo::StepSeconds);
    const bool aiming = _stage == Stage::Fighting && _show_for <= 0.0F && _rules.myTurn();
    // The whole glass: no touch may fire by mistake.
    GetHAL().useTapArea(aiming ? TapArea{glass::First, glass::First, glass::Size, glass::Size} : TapArea{}, true);
    if (!aiming) {
        _pointing    = false;
        _finger_down = false;
    }
    if (_stage == Stage::Placing) {
        place(controls, line);
    } else if (aiming) {
        aim(controls, line);
    }
}

void SeaGame::place(const duo::Controls& controls, duo::Line& line)
{
    if (controls.previous || controls.next) {
        _rules.deal(GetHAL().randomU32());
        audio::play_effect({EffectShape::Noise, 500.0F, 900.0F, 0.18F, 0.2F, 0.0F});
    } else if (controls.ok) {
        audio::play_ui_sfx(audio::UiSfx::Confirm);
        _stage = Stage::Placed;
        line.send({FleetReady});
        begin();
    }
}

// The next one that is not known yet, as in reading.
void SeaGame::moveAim(int change)
{
    for (int count = 0; count < Cells; ++count) {
        _aim = (_aim + change + Cells) % Cells;
        if (isFree(_aim)) {
            break;
        }
    }
    _aimed = true;
    audio::play_ui_sfx(audio::UiSfx::Navigate);
}

bool SeaGame::isFree(int cell) const
{
    return _rules.theirs()[static_cast<std::size_t>(cell)] == Mark::Unknown;
}

// The free square that is nearest to the finger. The one of before stays for a while, or it would tremble between two.
int SeaGame::nearestTo(float x, float y) const
{
    constexpr float Stay = 0.2F;
    int best             = -1;
    float best_away      = 0.0F;
    for (int cell = 0; cell < Cells; ++cell) {
        if (!isFree(cell)) {
            continue;
        }
        float away = std::hypot(x - static_cast<float>(centerX(cell)), y - static_cast<float>(centerY(cell))) /
                     static_cast<float>(CellSize);
        away -= _pointing && cell == _aim ? Stay : 0.0F;
        if (best < 0 || away < best_away) {
            best      = cell;
            best_away = away;
        }
    }
    return best;
}

void SeaGame::point(int x, int y)
{
    const int cell = nearestTo(static_cast<float>(x), static_cast<float>(y));
    if (cell >= 0 && (cell != _aim || !_pointing)) {
        _aim = cell;
        audio::play_ui_sfx(audio::UiSfx::Navigate);
    }
}

void SeaGame::fire(duo::Line& line)
{
    if (_aimed && _rules.shoot(_aim)) {
        line.send({ShotAt, static_cast<std::uint8_t>(_aim)});
        audio::play_effect({EffectShape::Noise, 1400.0F, 260.0F, 0.3F, 0.4F, 0.0F});
    } else {
        audio::play_ui_sfx(audio::UiSfx::Boundary);
    }
    _aimed = false;
}

// A finger is larger than a square, and covers it: the aim follows it until it leaves, and only the button fires.
void SeaGame::aim(const duo::Controls& controls, duo::Line& line)
{
    const auto finger = GetHAL().finger();
    const auto tap    = GetHAL().takeTap();
    if (finger) {
        if (!_finger_down) {
            _finger_down = true;
            _on_button   = finger->y >= FireFrom;
        }
        if (!_on_button) {
            point(finger->x, finger->y);
            _pointing = true;
        }
    } else {
        if (tap) {
            const bool button = _finger_down ? _on_button : tap->y >= FireFrom;
            if (!button) {
                point(tap->x, tap->y);
                _aimed = isFree(_aim);
            } else if (tap->y >= FireFrom) {
                fire(line);
            }
        }
        _pointing    = false;
        _finger_down = false;
        _on_button   = false;
    }
    if (!finger && (controls.previous || controls.next)) {
        moveAim(controls.next ? 1 : -1);
    }
}

void SeaGame::receive(const duo::Message& message, duo::Line& line)
{
    if (message.empty()) {
        return;
    }
    if (message[0] == FleetReady) {
        _peer_placed = true;
        begin();
    } else if (message[0] == ShotAt && message.size() == 2) {
        if (const auto answer = _rules.answer(message[1])) {
            line.send({AnswerTo, static_cast<std::uint8_t>(answer->cell), static_cast<std::uint8_t>(answer->mark),
                       static_cast<std::uint8_t>(answer->ship.cell), static_cast<std::uint8_t>(answer->ship.length),
                       static_cast<std::uint8_t>(answer->ship.down ? 1 : 0)});
            show(*answer, false);
        }
    } else if (message[0] == AnswerTo && message.size() == 6 && message[2] <= static_cast<std::uint8_t>(Mark::Sunk)) {
        Answer answer;
        answer.cell = message[1];
        answer.mark = static_cast<Mark>(message[2]);
        answer.ship = {message[3], message[4], message[5] != 0, message[4]};
        if (_rules.apply(answer)) {
            show(answer, true);
        }
    }
}

void SeaGame::show(const Answer& answer, bool mine)
{
    _shown      = answer;
    _shown_mine = mine;
    _show_for   = _rules.over() ? LastSeconds : LookSeconds;
    switch (answer.mark) {
        case Mark::Sunk:
            _news = "Sunk!";
            audio::play_effect({EffectShape::Noise, 700.0F, 90.0F, 0.7F, 0.45F, 0.1F});
            audio::play_effect(
                {EffectShape::Triangle, mine ? 523.0F : 330.0F, mine ? 1047.0F : 110.0F, 0.4F, 0.3F, 0.2F});
            duo::feel::pulse(1.0F);
            break;
        case Mark::Hit:
            _news = "Hit!";
            audio::play_effect({EffectShape::Noise, 900.0F, 160.0F, 0.35F, 0.4F, 0.1F});
            duo::feel::pulse(0.8F);
            break;
        default:
            _news = "Water";
            audio::play_effect({EffectShape::Sine, 500.0F, 180.0F, 0.2F, 0.3F, 0.1F});
            duo::feel::pulse(0.3F);
            break;
    }
}

/* --------------------------------- Drawing -------------------------------- */

void SeaGame::drawShip(gfx::Canvas& canvas, const Ship& ship, bool sunk) const
{
    const int x      = SeaX + ship.cell % Side * CellSize + 3;
    const int y      = SeaY + ship.cell / Side * CellSize + 3;
    const int length = ship.length * CellSize - 6;
    const int width  = ship.down ? CellSize - 6 : length;
    const int height = ship.down ? length : CellSize - 6;
    canvas.fillSmoothRoundRect(x, y, width, height, 9, sunk ? Wreck : Hull);
    canvas.fillSmoothRoundRect(x + 3, y + 3, width - 6, height - 6, 6, sunk ? 0xB7BFCE : Deck);
}

void SeaGame::drawMark(gfx::Canvas& canvas, int cell, Mark mark, bool on_ship) const
{
    const int x = centerX(cell);
    const int y = centerY(cell);
    if (mark == Mark::Miss) {
        canvas.fillSmoothCircle(x, y, 5, Foam);
    } else if (mark == Mark::Hit || (mark == Mark::Sunk && on_ship)) {
        canvas.fillSmoothCircle(x, y, 10, Flame);
        canvas.fillSmoothCircle(x, y + 1, 5, Cursor);
    } else if (mark == Mark::Sunk) {
        canvas.drawWideLine(x - 5, y - 5, x + 5, y + 5, 1.8F, Flame);
        canvas.drawWideLine(x + 5, y - 5, x - 5, y + 5, 1.8F, Flame);
    }
}

void SeaGame::drawSea(gfx::Canvas& canvas, bool mine) const
{
    canvas.fillSmoothRoundRect(SeaX - 5, SeaY - 5, SeaSize + 10, SeaSize + 10, 12, Theme.surface);
    for (int cell = 0; cell < Cells; ++cell) {
        const int x = SeaX + cell % Side * CellSize;
        const int y = SeaY + cell / Side * CellSize;
        canvas.fillRect(x, y, CellSize, CellSize, (cell % Side + cell / Side) % 2 == 0 ? Water : Deep);
    }
    if (mine) {
        for (const auto& ship : _rules.fleet()) {
            drawShip(canvas, ship, ship.sunk());
        }
    } else {
        for (int index = 0; index < _rules.sunkByMe(); ++index) {
            drawShip(canvas, _rules.found()[static_cast<std::size_t>(index)], true);
        }
    }
    const auto& marks = mine ? _rules.mine() : _rules.theirs();
    for (int cell = 0; cell < Cells; ++cell) {
        drawMark(canvas, cell, marks[static_cast<std::size_t>(cell)], false);
    }
    if (_show_for > 0.0F && _shown_mine != mine) {
        // A ring that opens where the last shot fell.
        const float passed = LookSeconds - std::min(LookSeconds, _show_for);
        const int radius   = 6 + static_cast<int>(std::lround(std::min(1.0F, passed * 2.0F) * 12.0F));
        for (int width = 0; width < 3; ++width) {
            canvas.drawCircle(centerX(_shown.cell), centerY(_shown.cell), radius + width,
                              _shown.mark == Mark::Miss ? White : Flame);
        }
    }
}

// The ships that still float, on the two sides.
void SeaGame::drawFleets(gfx::Canvas& canvas) const
{
    for (int index = 0; index < ShipCount; ++index) {
        const int y = Middle + (2 * index + 1 - ShipCount) * 9;
        canvas.fillSmoothCircle(Middle - FleetAside, y, 6,
                                index < ShipCount - _rules.lostShips() ? Hull : Theme.surface);
        canvas.fillSmoothCircle(Middle + FleetAside, y, 6,
                                index < ShipCount - _rules.sunkByMe() ? Flame : Theme.surface);
    }
}

void SeaGame::draw(gfx::Canvas& canvas)
{
    canvas.fillScreen(Theme.background);
    // After a shot the sea where it fell.
    const bool looking = _show_for > 0.0F;
    const bool mine = _stage != Stage::Fighting || (looking ? !_shown_mine : !_rules.myTurn() && !_rules.waitingFor());
    drawSea(canvas, mine);

    std::string title;
    if (_stage == Stage::Placing) {
        title = "Your fleet";
    } else if (_stage == Stage::Placed) {
        title = "Waiting for the other";
    } else if (looking) {
        title = _news;
    } else if (_rules.myTurn()) {
        title = _aimed && !_pointing ? "Fire, or aim again" : "Your turn: aim";
    } else {
        title = _rules.waitingFor() ? "..." : "The other one aims";
    }
    write(canvas, title.c_str(), Middle, TitleY, SmallFont, Theme.text, Theme.background);
    if (_stage != Stage::Fighting) {
        write(canvas, _stage == Stage::Placing ? "Arrows: new, tap: ready" : "Ready!", Middle, BottomY, SmallFont,
              Theme.secondary, Theme.background);
        return;
    }
    drawFleets(canvas);
    if (!looking && _rules.myTurn()) {
        drawAim(canvas);
        const bool ready = _aimed && !_pointing;
        canvas.fillSmoothRoundRect(FireX, FireY, FireWidth, FireHeight, FireHeight / 2, ready ? Flame : Theme.surface);
        write(canvas, "Fire", Middle, FireY + FireHeight / 2, ButtonFont, ready ? White : Theme.secondary,
              ready ? Flame : Theme.surface);
    }
}

// The row and the column too: the finger covers the square, but not where they begin and end.
void SeaGame::drawAim(gfx::Canvas& canvas) const
{
    if (!_aimed && !_pointing) {
        return;
    }
    const int x = SeaX + _aim % Side * CellSize;
    const int y = SeaY + _aim / Side * CellSize;
    for (int width = 0; width < 2; ++width) {
        canvas.drawRoundRect(x - width, SeaY - width, CellSize + 2 * width, SeaSize + 2 * width, 5, Cursor);
        canvas.drawRoundRect(SeaX - width, y - width, SeaSize + 2 * width, CellSize + 2 * width, 5, Cursor);
    }
    const int beat = static_cast<int>(std::lround(1.5F + 1.5F * std::sin(_time * 7.0F)));
    canvas.fillSmoothCircle(centerX(_aim), centerY(_aim), 10 + beat, White);
    canvas.fillSmoothCircle(centerX(_aim), centerY(_aim), 7 + beat, Flame);
}

void SeaGame::drawHint(gfx::Canvas& canvas, float seconds)
{
    constexpr int X    = 62;
    constexpr int Y    = 20;
    constexpr int Size = 29;
    const float turn   = std::fmod(seconds, 3.0F);
    for (int cell = 0; cell < 16; ++cell) {
        canvas.fillRect(X + cell % 4 * Size, Y + cell / 4 * Size, Size, Size,
                        (cell % 4 + cell / 4) % 2 == 0 ? Water : Deep);
    }
    canvas.fillSmoothRoundRect(X + Size + 3, Y + 2 * Size + 4, 2 * Size - 6, Size - 8, 9, Hull);
    canvas.fillSmoothRoundRect(X + Size + 6, Y + 2 * Size + 7, 2 * Size - 12, Size - 14, 6, Deck);
    // The aim follows the finger, then the button fires.
    const int column   = turn < 0.5F ? 0 : (turn < 1.0F ? 1 : 2);
    const int row      = turn < 0.8F ? 1 : 2;
    const int left     = X + column * Size;
    const int top      = Y + row * Size;
    const bool pressed = turn > 2.0F;
    for (int width = 0; width < 2; ++width) {
        canvas.drawRoundRect(left - width, Y - width, Size + 2 * width, 4 * Size + 2 * width, 5, Cursor);
        canvas.drawRoundRect(X - width, top - width, 4 * Size + 2 * width, Size + 2 * width, 5, Cursor);
    }
    canvas.fillSmoothCircle(left + Size / 2, top + Size / 2, pressed ? 12 : 9, pressed ? Flame : White);
    canvas.fillSmoothCircle(left + Size / 2, top + Size / 2, 6, pressed ? Cursor : Flame);
    canvas.fillSmoothRoundRect(Middle - 36, Y + 4 * Size + 8, 72, 26, 13, turn > 1.3F ? Flame : Theme.surface);
    write(canvas, "Fire", Middle, Y + 4 * Size + 21, SmallFont, turn > 1.3F ? White : Theme.secondary,
          turn > 1.3F ? Flame : Theme.surface);
}

}  // namespace sea_battle
