/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "sumo_game.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/audio/audio.h>
#include <apps/common/duo_game/feel.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/discs.h>
#include <apps/common/gfx/ring.h>
#include <apps/common/motion_game/drawing.h>
#include <assets/assets.h>
#include <cmath>
#include <hal/hal.h>

using audio::EffectShape;
using motion_game::write;

namespace {

constexpr int Middle = 120;
// Pixels for each unit of the rules, the same on every device: the table reaches the rim, where the points are.
constexpr float Zoom        = 1.6F;
constexpr float RopeWidth   = 5.0F;
constexpr float RimRadius   = 160.5F;
constexpr float DotRadius   = 6.0F;
constexpr float DotDegrees  = 11.0F;
constexpr int StepsPerState = 2;
constexpr float GoSeconds   = 0.7F;

constexpr std::uint32_t Mine      = 0x5B8FDC;
constexpr std::uint32_t MineDark  = 0x34629F;
constexpr std::uint32_t Their     = 0xE0705A;
constexpr std::uint32_t TheirDark = 0xA3463A;
constexpr std::uint32_t White     = 0xFFFFFF;
constexpr std::uint32_t Rope      = 0xC98D5B;
constexpr std::uint32_t Gold      = 0xF6C453;
constexpr std::uint32_t Charging  = 0xB9CFEF;
constexpr std::uint32_t Mark      = 0xF1DDCB;
constexpr std::uint32_t Empty     = 0xEBC5BA;

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont TitleFont{&font_noto_sans_semibold_32};

// A marble with a face, that looks where it goes. Its parts were drawn for a radius of 17 pixels.
void drawMarble(gfx::Canvas& canvas, float x, float y, float radius, sumo::Vector look, std::uint32_t color,
                std::uint32_t dark)
{
    if (radius < 2.0F) {
        return;
    }
    const float part = radius / 17.0F;
    canvas.fillDot(x, y, radius, dark);
    canvas.fillDot(x, y, radius - 2.0F * part, color);
    if (radius < 9.0F) {
        return;
    }
    const float pace   = std::max(60.0F, std::hypot(look.x, look.y));
    const float across = look.x / pace * 4.0F;
    const float down   = look.y / pace * 4.0F;
    for (const float side : {-5.0F, 5.0F}) {
        canvas.fillDot(x + (side + across) * part, y + down * part, 4.2F * part, White);
        canvas.fillDot(x + (side + across * 1.33F) * part, y + down * 1.33F * part, 2.2F * part, dark);
    }
    // The band of a wrestler.
    canvas.fillDot(x + (5.7F + across / 3.0F) * part, y - 15.0F * part, 3.4F * part, dark);
}

// The points are on the rim, around the middle of the side of their player.
void drawPoints(gfx::Canvas& canvas, float middle, int points, std::uint32_t color)
{
    for (int index = 0; index < sumo::PointsToWin; ++index) {
        // From the left, on both sides.
        const float degrees = (static_cast<float>(index) - 1.0F) * DotDegrees * (middle > 90.0F ? -1.0F : 1.0F);
        const float angle   = (middle + degrees) * 3.14159265F / 180.0F;
        canvas.fillDot(Middle + std::sin(angle) * RimRadius, Middle - std::cos(angle) * RimRadius, DotRadius,
                       index < points ? color : White);
    }
}

}  // namespace

namespace sumo {

void SumoGame::start(const duo::Round& round, std::uint32_t)
{
    _go_left = 0.0F;
    _shake   = 0.0F;
    _steps   = 0;
    _sparks.clear();
    _rules.start(round.host);
}

void SumoGame::step(const duo::Controls& controls, duo::Line& line)
{
    constexpr float Seconds = duo::StepSeconds;
    _go_left                = std::max(0.0F, _go_left - Seconds);
    _shake                  = std::max(0.0F, _shake - Seconds);
    _sparks.step(Seconds, 0.0F, 2.0F);
    happen(_rules.step({controls.motion.tiltX(), controls.motion.tiltY()}, controls.anyPressed, Seconds));
    if (auto news = _rules.takeNews()) {
        line.send(std::move(*news));
    }
    if (++_steps % StepsPerState == 0) {
        if (auto state = _rules.state(); !state.empty()) {
            line.state(std::move(state));
        }
    }
}

void SumoGame::receive(const duo::Message& message, duo::Line&)
{
    happen(_rules.receive(message));
}

void SumoGame::receiveState(const duo::Message& message)
{
    const auto before = _rules.phase();
    _rules.receiveState(message);
    if (before == Phase::Ready && _rules.phase() == Phase::Fighting) {
        happen(Go);
    }
}

void SumoGame::happen(std::uint8_t events)
{
    const Vector mine  = _rules.mine().place;
    const Vector their = _rules.their().place;
    if ((events & Go) != 0) {
        _go_left = GoSeconds;
        audio::play_effect({EffectShape::Triangle, 880.0F, 880.0F, 0.18F, 0.35F, 0.0F});
        duo::feel::pulse(0.5F);
    }
    if ((events & Bump) != 0) {
        const float strength = std::clamp(_rules.bump() / 320.0F, 0.2F, 1.0F);
        _shake               = 0.12F * strength;
        _sparks.burst((mine.x + their.x) / 2.0F, (mine.y + their.y) / 2.0F, 4 + static_cast<int>(strength * 8.0F),
                      140.0F, 0.35F, 4.0F, Gold, GetHAL().randomU32());
        audio::play_effect(
            {EffectShape::Triangle, 240.0F + 160.0F * strength, 120.0F, 0.09F, 0.2F + 0.25F * strength, 0.0F});
        duo::feel::pulse(0.3F + 0.6F * strength);
    }
    if ((events & (Dashed | TheyDash)) != 0) {
        const bool own    = (events & Dashed) != 0;
        const auto& place = own ? mine : their;
        _sparks.burst(place.x, place.y, 8, 90.0F, 0.3F, 4.0F, own ? Mine : Their, GetHAL().randomU32());
        audio::play_effect({EffectShape::Noise, own ? 1800.0F : 1100.0F, 500.0F, 0.12F, 0.2F, 0.0F});
    }
    if ((events & Fell) != 0) {
        audio::play_effect({EffectShape::Triangle, 440.0F, 110.0F, 0.6F, 0.35F, 0.0F});
        duo::feel::pulse(1.0F);
    }
    if ((events & Won) != 0) {
        audio::play_effect({EffectShape::Sine, 784.0F, 784.0F, 0.08F, 0.3F, 0.0F});
        audio::play_effect({EffectShape::Sine, 1047.0F, 1047.0F, 0.18F, 0.3F, 0.09F});
    }
}

/* --------------------------------- Drawing -------------------------------- */

void SumoGame::draw(gfx::Canvas& canvas)
{
    const float shake = _shake > 0.0F ? (_steps % 4 < 2 ? 2.0F : -2.0F) : 0.0F;
    const float x     = static_cast<float>(Middle) + shake;
    const float y     = static_cast<float>(Middle);
    // Where the table was, then what is left of it.
    const float table = _rules.table() * Zoom;
    gfx::fillDiscs(canvas, x, y, Theme.background,
                   {{FirstTable * Zoom + RopeWidth, Empty}, {table + RopeWidth, Rope}, {table, Theme.surface}});
    if (table > 46.0F) {
        const int left = static_cast<int>(x) - 19;
        canvas.fillSmoothRoundRect(left, Middle - 20, 38, 7, 3, Mark);
        canvas.fillSmoothRoundRect(left, Middle + 13, 38, 7, 3, Mark);
    }
    drawPoints(canvas, 180.0F, _rules.points(), Mine);
    drawPoints(canvas, 0.0F, _rules.theirPoints(), Their);

    const bool falling = _rules.phase() == Phase::Fallen;
    const float fallen = falling ? std::max(0.0F, 1.0F - _rules.seconds() / 0.7F) : 1.0F;
    const auto place   = [x, y](const Marble& marble) {
        return Vector{x + marble.place.x * Zoom, y + marble.place.y * Zoom};
    };
    const Vector their = place(_rules.their());
    const Vector mine  = place(_rules.mine());
    drawMarble(canvas, their.x, their.y, MarbleRadius * Zoom * (falling && !_rules.iFell() ? fallen : 1.0F),
               _rules.their().speed, Their, TheirDark);
    const float own = MarbleRadius * Zoom * (falling && _rules.iFell() ? fallen : 1.0F);
    drawMarble(canvas, mine.x, mine.y, own, _rules.mine().speed, Mine, MineDark);
    if (_rules.phase() == Phase::Fighting) {
        // Full when the dash is ready.
        const float charge = _rules.dashCharge();
        gfx::drawRing(canvas, {mine.x, mine.y, own + 6.0F, 4.0F}, charge, charge >= 1.0F ? Gold : Charging);
    }
    for (const auto& spark : _sparks.items()) {
        if (spark.alive()) {
            canvas.fillDot(x + spark.x * Zoom, y + spark.y * Zoom, std::max(1.0F, spark.currentRadius() * 1.3F),
                           spark.color);
        }
    }

    const char* text    = nullptr;
    std::uint32_t color = Theme.text;
    if (_rules.phase() == Phase::Ready) {
        text = "Ready";
    } else if (_go_left > 0.0F) {
        text = "Go!";
    } else if (falling) {
        text  = _rules.iFell() ? "Ouch!" : "Point!";
        color = _rules.iFell() ? TheirDark : MineDark;
    }
    if (text != nullptr) {
        canvas.fillSmoothRoundRect(Middle - 62, Middle - 24, 124, 48, 24, White);
        write(canvas, text, Middle, Middle, TitleFont, color, White);
    }
}

void SumoGame::drawHint(gfx::Canvas& canvas, float seconds)
{
    constexpr int Y   = 88;
    const float angle = std::sin(seconds * 1.8F) * 14.0F;
    motion_game::drawDevice(canvas, Middle, Y, angle, Theme.text, Theme.accent);
    canvas.fillSmoothCircle(Middle, Y, 43, Rope);
    canvas.fillSmoothCircle(Middle, Y, 40, Theme.surface);
    const float push = std::sin(seconds * 1.8F - 0.5F) * 9.0F;
    drawMarble(canvas, static_cast<float>(Middle) - 13.0F + push, static_cast<float>(Y), 13.0F, {60.0F, 0.0F}, Mine,
               MineDark);
    drawMarble(canvas, static_cast<float>(Middle) + 14.0F + push, static_cast<float>(Y), 13.0F, {-60.0F, 0.0F}, Their,
               TheirDark);
}

}  // namespace sumo
