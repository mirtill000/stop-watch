/*
 * SPDX-FileCopyrightText: 2027 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "dive_game.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/audio/audio.h>
#include <apps/common/gfx/glass.h>
#include <apps/common/haptics/haptics.h>
#include <apps/common/motion_game/drawing.h>
#include <array>
#include <assets/assets.h>
#include <cmath>
#include <hal/hal.h>

using audio::EffectShape;
using motion_game::write;

namespace {

constexpr int Middle = 120;
// The submarine is a little above the middle: what matters is under it.
constexpr float SubY       = 102.0F;
constexpr float WallEvery  = 7.0F;
constexpr int WaveDots     = 60;
constexpr int AirWidth     = 92;
constexpr float AlarmFrom  = 10.0F;
constexpr float EyesFrom   = 120.0F;
constexpr float LeastShown = 0.03F;

constexpr std::uint32_t Abyss    = 0x000000;
constexpr std::uint32_t Water    = 0x0B2A3A;
constexpr std::uint32_t NearLamp = 0x143F55;
constexpr std::uint32_t Wall     = 0x62E0E8;
constexpr std::uint32_t Wave     = 0x2C8C99;
constexpr std::uint32_t Gold     = 0xFFD36B;
constexpr std::uint32_t Monster  = 0xFF7A6B;
constexpr std::uint32_t Tooth    = 0xFFF4E3;
constexpr std::uint32_t AirBlue  = 0x9BE7FF;
constexpr std::uint32_t Body     = 0xF6C453;
constexpr std::uint32_t BodyDark = 0xC98A2B;
constexpr std::uint32_t Glass    = 0xBFF1FF;
constexpr std::uint32_t White    = 0xFFFFFF;
constexpr std::uint32_t Panel    = 0x15303C;
constexpr std::uint32_t Alert    = 0xFF6B6B;

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};

int rounded(float value)
{
    return static_cast<int>(std::lround(value));
}

// On black, a color that is going out.
std::uint32_t faded(std::uint32_t color, float part)
{
    const auto strength = static_cast<std::uint32_t>(std::clamp(part, 0.0F, 1.0F) * 256.0F);
    return ((color >> 16U) * strength >> 8U) << 16U | ((color >> 8U & 0xFFU) * strength >> 8U) << 8U |
           ((color & 0xFFU) * strength >> 8U);
}

void drawSubmarine(gfx::Canvas& canvas, float x, float y, bool left, float turn)
{
    const float way = left ? -1.0F : 1.0F;
    const int at_x  = rounded(x);
    const int at_y  = rounded(y);
    // Propeller, tower, hull, window.
    canvas.fillDot(x - way * 14.0F, y - 4.0F * std::sin(turn), 2.5F, Glass);
    canvas.fillDot(x - way * 14.0F, y + 4.0F * std::sin(turn), 2.5F, Glass);
    canvas.fillSmoothRoundRect(at_x - 4, at_y - 13, 8, 9, 3, BodyDark);
    canvas.fillSmoothRoundRect(at_x - 13, at_y - 7, 26, 15, 7, Body);
    canvas.fillDot(x + way * 5.0F, y, 4.5F, BodyDark);
    canvas.fillDot(x + way * 5.0F, y, 3.0F, Glass);
}

// Seen by the sonar: outline and teeth.
void drawFish(gfx::Canvas& canvas, float x, float y, bool left, float part)
{
    const float way  = left ? -1.0F : 1.0F;
    const auto color = faded(Monster, part);
    canvas.fillDot(x - way * 11.0F, y - 4.0F, 4.0F, color);
    canvas.fillDot(x - way * 11.0F, y + 4.0F, 4.0F, color);
    canvas.fillDot(x, y, 10.0F, color);
    canvas.fillDot(x + way * 2.0F, y - 3.0F, 3.0F, faded(Tooth, part));
    canvas.fillDot(x + way * 3.0F, y - 3.0F, 1.5F, Abyss);
    for (int tooth = 0; tooth < 3; ++tooth) {
        canvas.fillDot(x + way * (2.0F + 3.0F * static_cast<float>(tooth)), y + 4.0F, 1.5F, faded(Tooth, part));
    }
}

}  // namespace

namespace deep_dive {

void DiveGame::start()
{
    _rules.start(GetHAL().randomU32());
    _bubbles.clear();
    _camera = _rules.place();
    _time   = 0.0F;
    _alarm  = 0.0F;
    _left   = false;
}

void DiveGame::step(const motion_game::Controls& controls)
{
    constexpr float Seconds = motion_game::StepSeconds;
    _time += Seconds;
    _bubbles.step(Seconds, -40.0F, 1.5F);
    const bool ping = controls.okTapped || controls.previous || controls.next;
    showEvents(_rules.step({controls.motion.tiltX(), controls.motion.tiltY()}, ping, Seconds));
    if (std::abs(_rules.speed().x) > 6.0F) {
        _left = _rules.speed().x < 0.0F;
    }
    const float follow = std::min(1.0F, Seconds * 7.0F);
    _camera.x += (_rules.place().x - _camera.x) * follow;
    _camera.y += (_rules.place().y - _camera.y) * follow;
    if (_rules.air() < AlarmFrom) {
        _alarm -= Seconds;
        if (_alarm <= 0.0F) {
            _alarm = 0.35F + _rules.air() * 0.07F;
            audio::play_effect({EffectShape::Triangle, 740.0F, 740.0F, 0.05F, 0.25F, 0.0F});
        }
    } else {
        _alarm = 0.0F;
    }
}

void DiveGame::showEvents(std::uint16_t events)
{
    const auto& last = _rules.lastPlace();
    if ((events & Pinged) != 0) {
        audio::play_effect({EffectShape::Sine, 1480.0F, 1400.0F, 0.5F, 0.3F, 0.0F});
        audio::play_effect({EffectShape::Sine, 1480.0F, 1380.0F, 0.5F, 0.08F, 0.45F});
    }
    if ((events & Woken) != 0) {
        audio::play_effect({EffectShape::Triangle, 95.0F, 62.0F, 0.5F, 0.35F, 0.25F});
    }
    if ((events & Bumped) != 0) {
        audio::play_effect({EffectShape::Noise, 500.0F, 150.0F, 0.18F, 0.35F, 0.0F});
        haptics::buzz(40);
        _bubbles.burst(last.x, last.y, 6, 50.0F, 0.9F, 3.0F, AirBlue, GetHAL().randomU32());
    }
    if ((events & Bitten) != 0) {
        audio::play_effect({EffectShape::Square, 190.0F, 70.0F, 0.3F, 0.35F, 0.0F});
        audio::play_effect({EffectShape::Noise, 1400.0F, 300.0F, 0.25F, 0.35F, 0.0F});
        haptics::buzz(180);
        _bubbles.burst(last.x, last.y, 14, 90.0F, 1.1F, 4.5F, AirBlue, GetHAL().randomU32());
    }
    if ((events & Air) != 0) {
        audio::play_effect({EffectShape::Sine, 400.0F, 900.0F, 0.22F, 0.3F, 0.0F});
        _bubbles.burst(last.x, last.y, 8, 60.0F, 0.8F, 3.0F, AirBlue, GetHAL().randomU32());
    }
    if ((events & Pearl) != 0) {
        audio::play_effect({EffectShape::Triangle, 988.0F, 988.0F, 0.07F, 0.25F, 0.0F});
        audio::play_effect({EffectShape::Triangle, 1319.0F, 1319.0F, 0.15F, 0.25F, 0.07F});
        _bubbles.burst(last.x, last.y, 8, 70.0F, 0.6F, 3.0F, Gold, GetHAL().randomU32());
    }
}

std::string DiveGame::summary() const
{
    const int pearls = _rules.pearls();
    return std::to_string(_rules.metres()) + " m, " + std::to_string(pearls) + (pearls == 1 ? " pearl" : " pearls");
}

/* --------------------------------- Drawing -------------------------------- */

void DiveGame::drawCave(gfx::Canvas& canvas) const
{
    const float left  = static_cast<float>(Middle) - _camera.x;
    const float top   = SubY - _camera.y;
    const Vector sub  = _rules.place();
    const float sub_y = sub.y + top;
    // The lamp does not go through the rock.
    const auto light = [&](float radius, std::uint32_t color) {
        const float scale = canvas.scale();
        const float zero  = canvas.pixelX(0.0F);
        const float high  = canvas.pixelY(0.0F);
        const auto tint   = canvas.tint(color);
        for (int row = rounded(canvas.pixelY(sub_y - radius)); row <= rounded(canvas.pixelY(sub_y + radius)); ++row) {
            const float place = (static_cast<float>(row) - high) / scale;
            const float down  = place - sub_y;
            const float reach = std::sqrt(std::max(0.0F, radius * radius - down * down));
            const float y     = place - top;
            const int from    = rounded((std::max(sub.x - reach, _rules.leftWall(y)) + left) * scale + zero);
            const int to      = rounded((std::min(sub.x + reach, _rules.rightWall(y)) + left) * scale + zero);
            if (to > from && y > -20.0F) {
                canvas.pixels().fillRect(from, row, to - from, 1, tint);
            }
        }
    };
    light(LampRadius, Water);
    light(LampRadius * 0.68F, NearLamp);

    for (const auto& ping : _rules.pings()) {
        const float radius = ping.age * PingSpeed;
        if (ping.age < 0.0F || radius > PingReach) {
            continue;
        }
        const auto color = faded(Wave, 1.0F - radius / PingReach);
        for (int dot = 0; dot < WaveDots; ++dot) {
            const float angle = 6.2831853F * static_cast<float>(dot) / WaveDots;
            const float y     = ping.from.y + std::sin(angle) * radius;
            const float x     = ping.from.x + std::cos(angle) * radius;
            if (x > _rules.leftWall(y) && x < _rules.rightWall(y)) {
                canvas.fillDot(x + left, y + top, 1.7F, color);
            }
        }
    }

    // From whole places of the cave, so that the dots do not slide along the walls.
    const float first = std::floor((glass::First - top) / WallEvery) * WallEvery;
    for (float y = first; y + top < static_cast<float>(glass::Last); y += WallEvery) {
        for (const float x : {_rules.leftWall(y), _rules.rightWall(y)}) {
            const float away = std::hypot(x - sub.x, y - sub.y);
            const float lamp = std::clamp((LampRadius + 8.0F - away) / 16.0F, 0.0F, 0.8F);
            const float part = std::max(_rules.shown({x, y}), lamp);
            if (part > LeastShown && glass::showsAround(x + left, y + top, 4.0F)) {
                canvas.fillDot(x + left, y + top, 1.6F + 1.6F * part, faded(Wall, part));
            }
        }
    }
}

void DiveGame::drawThings(gfx::Canvas& canvas) const
{
    const float left = static_cast<float>(Middle) - _camera.x;
    const float top  = SubY - _camera.y;
    for (const auto& thing : _rules.things()) {
        const float x = thing.place.x + left;
        const float y = thing.place.y + top;
        if (thing.kind == Kind::Nothing || !glass::showsAround(x, y, 16.0F)) {
            continue;
        }
        const float away = std::hypot(thing.place.x - _rules.place().x, thing.place.y - _rules.place().y);
        const float part =
            std::max(_rules.shown(thing.place), std::clamp((LampRadius + 10.0F - away) / 14.0F, 0.0F, 1.0F));
        // Each one shines in its own time.
        const float glow = 0.38F + 0.17F * std::sin(_time * 2.3F + thing.goal.y);
        switch (thing.kind) {
            case Kind::Pearl:
                if (part > LeastShown) {
                    canvas.fillDot(x, y, 7.0F, faded(White, part));
                    canvas.fillDot(x, y, 5.5F, faded(Gold, std::max(part, glow)));
                    canvas.fillDot(x - 2.0F, y - 2.0F, 1.6F, faded(White, part));
                } else {
                    canvas.fillDot(x, y, 3.0F, faded(Gold, glow));
                }
                break;
            case Kind::Fish:
                if (part > LeastShown) {
                    drawFish(canvas, x, y, thing.left, part);
                } else if (thing.awake > 0.0F && away < EyesFrom) {
                    canvas.fillDot(x - 4.0F, y - 2.0F, 2.0F, Monster);
                    canvas.fillDot(x + 4.0F, y - 2.0F, 2.0F, Monster);
                }
                // The same light of a pearl, from afar.
                canvas.fillDot(x + (thing.left ? -8.0F : 8.0F), y - 14.0F, 3.0F, faded(Gold, glow));
                break;
            case Kind::Bubble:
                if (part > LeastShown) {
                    canvas.fillDot(x, y, 9.0F, faded(AirBlue, part));
                    canvas.fillDot(x, y, 7.0F, faded(Water, part));
                    canvas.fillDot(x - 3.0F, y - 3.0F, 2.0F, faded(White, part));
                }
                break;
            default:
                break;
        }
    }
}

void DiveGame::drawTop(gfx::Canvas& canvas) const
{
    const bool low = _rules.air() < AlarmFrom;
    const int left = Middle - AirWidth / 2;
    write(canvas, std::to_string(_rules.score()).c_str(), Middle, -18, SmallFont, White, Abyss);
    canvas.fillSmoothRoundRect(left - 3, -5, AirWidth + 6, 14, 7, Panel);
    const int width = rounded(static_cast<float>(AirWidth) * _rules.air() / MostAir);
    if (width > 0) {
        canvas.fillSmoothRoundRect(left, -2, std::max(8, width), 8, 4,
                                   low && static_cast<int>(_time * 6.0F) % 2 == 0 ? Alert : AirBlue);
    }
}

void DiveGame::draw(gfx::Canvas& canvas)
{
    canvas.fillScreen(Abyss);
    drawCave(canvas);
    drawThings(canvas);
    const float left = static_cast<float>(Middle) - _camera.x;
    const float top  = SubY - _camera.y;
    for (const auto& item : _bubbles.items()) {
        if (item.alive()) {
            canvas.fillDot(item.x + left, item.y + top, std::max(0.8F, item.currentRadius()), item.color);
        }
    }
    // Blinks while nothing can bite it.
    if (!_rules.hurt() || static_cast<int>(_time * 10.0F) % 2 == 0) {
        drawSubmarine(canvas, _rules.place().x + left, _rules.place().y + top, _left, _time * 18.0F);
    }
    drawTop(canvas);
}

void DiveGame::drawHint(gfx::Canvas& canvas, float seconds)
{
    constexpr int Left = 24;
    constexpr int Top  = 20;
    canvas.fillSmoothRoundRect(Left, Top, 192, 140, 26, Abyss);
    // A light in the dark, then the sonar tells what it is.
    const float time = std::fmod(seconds, 3.4F);
    const float x    = 72.0F;
    const float y    = 92.0F;
    const auto shown = [time](float away) {
        const float late = time - 0.5F - away / 130.0F;
        return late < 0.0F ? 0.0F : std::max(0.0F, 1.0F - late / 1.9F);
    };
    if (time > 0.5F && time < 1.6F) {
        const float radius = (time - 0.5F) * 130.0F;
        for (int dot = 0; dot < 48; ++dot) {
            const float angle = 6.2831853F * static_cast<float>(dot) / 48.0F;
            const float at_x  = x + std::cos(angle) * radius;
            const float at_y  = y + std::sin(angle) * radius;
            if (at_x > Left + 8 && at_x < Left + 184 && at_y > Top + 8 && at_y < Top + 132) {
                canvas.fillDot(at_x, at_y, 1.7F, faded(Wave, 1.0F - radius / 170.0F));
            }
        }
    }
    canvas.fillDot(x, y, 30.0F, Water);
    drawSubmarine(canvas, x, y, false, seconds * 18.0F);
    for (int dot = 0; dot < 22; ++dot) {
        const float at_x = static_cast<float>(Left) + 16.0F + static_cast<float>(dot) * 7.6F;
        const float bend = std::sin(static_cast<float>(dot) * 0.55F) * 7.0F;
        for (const float at_y : {42.0F + bend, 140.0F + bend}) {
            const float part = shown(std::hypot(at_x - x, at_y - y));
            if (part > LeastShown) {
                canvas.fillDot(at_x, at_y, 1.6F + 1.6F * part, faded(Wall, part));
            }
        }
    }
    const float part = shown(104.0F);
    if (part > LeastShown) {
        drawFish(canvas, 178.0F, 98.0F, true, part);
    }
    canvas.fillDot(170.0F, 84.0F, 3.0F, faded(Gold, 0.8F));
}

}  // namespace deep_dive
