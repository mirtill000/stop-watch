/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "defuse_game.h"

#include "symbols.h"

#include <algorithm>
#include <apps/common/audio/audio.h>
#include <apps/common/duo_game/feel.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/discs.h>
#include <apps/common/motion_game/drawing.h>
#include <assets/assets.h>
#include <cmath>
#include <cstdio>
#include <hal/hal.h>

using audio::EffectShape;
using motion_game::write;

namespace {

constexpr int Middle          = 120;
constexpr int StepsPerState   = 15;
constexpr float NewsSeconds   = 0.8F;
constexpr float FlashSeconds  = 0.55F;
constexpr float DarkSeconds   = 0.25F;
constexpr float PauseSeconds  = 1.3F;
constexpr float ButtonSeconds = 0.3F;
constexpr int LastSeconds     = 20;

constexpr std::uint32_t Alert = 0xE4584F;
constexpr std::uint32_t Good  = 0x5DB36B;
constexpr std::uint32_t Soft  = 0xC3D7DE;
constexpr std::uint32_t Case  = 0x3F5F6C;
constexpr std::uint32_t White = 0xFFFFFF;
constexpr std::uint32_t Unlit = 0x5E7F8C;
constexpr std::uint32_t Lit   = 0xF6C453;
constexpr std::uint32_t Dark  = 0x2F4A55;
// On the bomb, that is dark.
constexpr std::uint32_t Pale    = 0xDCEAEF;
constexpr std::uint32_t Warning = 0xFF8E84;

// The bomb and the manual are as round as the glass. On the rim around them: the parts, and the mistakes.
constexpr float EdgeRadius = 151.0F;
constexpr float CaseRadius = 145.0F;
constexpr float RimRadius  = 160.0F;
constexpr int LowestText   = 215;

constexpr int WireTop   = 47;
constexpr int WireEvery = 35;
constexpr int WireHalf  = 16;
constexpr int KeyAside  = 52;
constexpr int KeyTop    = 72;
constexpr int KeyEvery  = 80;
constexpr int KeyWidth  = 92;
constexpr int KeyHeight = 70;
// What is chosen with a finger. Below it the middle of the glass is OK, as always.
constexpr TapArea PlayArea{-20, 30, 280, 166};

// The kinds of news.
constexpr std::uint8_t Happened = 1;

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont HeaderFont{&font_noto_sans_semibold_20};
const lgfx::LVGLFont TitleFont{&font_noto_sans_semibold_24};
const lgfx::LVGLFont LargeFont{&font_noto_sans_semibold_32};

std::string clock(float seconds)
{
    const int left = static_cast<int>(std::ceil(seconds));
    char text[16]  = {};
    std::snprintf(text, sizeof(text), "%d:%02d", left / 60, left % 60);
    return text;
}

// The same names on every device, because they are told aloud. Here they are written on the glass.
const char* nameOf(defuse::Button button)
{
    return button == defuse::Button::Left ? "Left" : (button == defuse::Button::Ok ? "OK" : "Right");
}

// Half as wide as the bomb is, as far from its middle.
int halfWidth(int y)
{
    const auto down = static_cast<float>(y - Middle);
    return static_cast<int>(std::sqrt(CaseRadius * CaseRadius - down * down));
}

void drawOnRim(gfx::Canvas& canvas, float degrees, std::uint32_t color)
{
    const float angle = degrees * 3.14159265F / 180.0F;
    canvas.fillDot(Middle + std::sin(angle) * RimRadius, Middle - std::cos(angle) * RimRadius, 6.0F, color);
}

// Which wire or key was touched, or -1.
int wireAt(int y)
{
    const int from = y - WireTop + WireHalf;
    return from >= 0 && from / WireEvery < defuse::WireCount ? from / WireEvery : -1;
}

int keyAt(int x, int y)
{
    const int row = y < KeyTop + KeyEvery / 2 ? 0 : 1;
    return std::abs(y - KeyTop - row * KeyEvery) <= KeyHeight / 2 ? row * 2 + (x < Middle ? 0 : 1) : -1;
}

}  // namespace

namespace defuse {

void DefuseGame::prepare(const duo::Round& round)
{
    _holds = round.first();
    if (round.number == 0) {
        _defused = 0;
    }
}

void DefuseGame::start(const duo::Round& round, std::uint32_t)
{
    // Both have seen the same bombs.
    _level = _defused;
    _bomb.start(round.seed, _level);
    _steps      = 0;
    _chosen     = 0;
    _page       = 0;
    _time       = 0.0F;
    _flash_time = 0.0F;
    _since      = 0.0F;
    _wrong_left = 0.0F;
    _right_left = 0.0F;
    _armed      = false;
}

void DefuseGame::step(const duo::Controls& controls, duo::Line& line)
{
    constexpr float Seconds = duo::StepSeconds;
    _time += Seconds;
    _flash_time += Seconds;
    _since += Seconds;
    _wrong_left = std::max(0.0F, _wrong_left - Seconds);
    _right_left = std::max(0.0F, _right_left - Seconds);
    if (!_holds) {
        const int turn = (controls.next || controls.ok ? 1 : 0) - (controls.previous ? 1 : 0);
        if (turn != 0) {
            _page = (_page + turn + KindCount) % KindCount;
            audio::play_ui_sfx(audio::UiSfx::Navigate);
        }
        // Until the other one tells it again. It never explodes here first.
        _bomb.told(_bomb.stageNumber(), _bomb.mistakes(), std::max(0.0F, _bomb.secondsLeft() - Seconds));
        return;
    }
    const auto events = _bomb.step(Seconds);
    if (events != 0) {
        happen(events);
        if ((events & Exploded) != 0) {
            tell(events, line);
            return;
        }
    }
    touch(controls, line);
    if (++_steps % StepsPerState == 0 && !_bomb.over()) {
        const auto left = static_cast<int>(std::lround(_bomb.secondsLeft() * 10.0F));
        line.state({static_cast<std::uint8_t>(_bomb.stageNumber()), static_cast<std::uint8_t>(_bomb.mistakes()),
                    static_cast<std::uint8_t>(left & 0xFF), static_cast<std::uint8_t>(left >> 8)});
    }
}

// A finger chooses, and the second time it presses: it covers what it touches, and a mistake costs too much.
bool DefuseGame::tapped()
{
    const auto kind = _bomb.stage().kind;
    const bool used = kind == Kind::Wires || kind == Kind::Symbols;
    GetHAL().useTapArea(used ? PlayArea : TapArea{});
    const auto tap = used ? GetHAL().takeTap() : std::nullopt;
    if (!tap) {
        return false;
    }
    const int place = kind == Kind::Wires ? wireAt(tap->y) : keyAt(tap->x, tap->y);
    if (place < 0) {
        return false;
    }
    if (_armed && place == _chosen) {
        return true;
    }
    _chosen = place;
    _armed  = true;
    audio::play_ui_sfx(audio::UiSfx::Navigate);
    return false;
}

void DefuseGame::touch(const duo::Controls& controls, duo::Line& line)
{
    std::uint8_t events = 0;
    const int turn      = (controls.next ? 1 : 0) - (controls.previous ? 1 : 0);
    const bool press    = tapped() || controls.ok;
    const auto choose   = [this, turn](int count) {
        if (turn != 0) {
            _chosen = (_chosen + turn + count) % count;
            _armed  = false;
            audio::play_ui_sfx(audio::UiSfx::Navigate);
        }
    };
    switch (_bomb.stage().kind) {
        case Kind::Wires:
            choose(WireCount);
            events = press ? _bomb.cutWire(_chosen) : 0;
            break;
        case Kind::Symbols:
            choose(KeyCount);
            events = press ? _bomb.pressKey(_chosen) : 0;
            break;
        case Kind::Lights:
            // A button that is held repeats: it would be a mistake.
            if (controls.anyPressed && (controls.ok || turn != 0) && _since >= ButtonSeconds) {
                _since = 0.0F;
                events = _bomb.pressButton(controls.ok ? Button::Ok : (turn < 0 ? Button::Left : Button::Right));
            }
            break;
        case Kind::Dial:
            choose(10);
            events = press ? _bomb.setDial(_chosen) : 0;
            break;
    }
    if (events != 0) {
        _armed = false;
        happen(events);
        tell(events, line);
    }
}

void DefuseGame::tell(std::uint8_t events, duo::Line& line)
{
    const auto left = static_cast<int>(std::lround(_bomb.secondsLeft() * 10.0F));
    line.send({Happened, events, static_cast<std::uint8_t>(_bomb.stageNumber()),
               static_cast<std::uint8_t>(_bomb.mistakes()), static_cast<std::uint8_t>(left & 0xFF),
               static_cast<std::uint8_t>(left >> 8)});
}

void DefuseGame::happen(std::uint8_t events)
{
    if ((events & Exploded) != 0) {
        audio::play_effect({EffectShape::Noise, 700.0F, 90.0F, 0.9F, 0.6F, 0.0F});
        duo::feel::pulse(1.0F);
        return;
    }
    if ((events & Defused) != 0) {
        ++_defused;
        audio::play_effect({EffectShape::Sine, 784.0F, 784.0F, 0.1F, 0.3F, 0.0F});
        audio::play_effect({EffectShape::Sine, 988.0F, 988.0F, 0.1F, 0.3F, 0.11F});
        audio::play_effect({EffectShape::Sine, 1319.0F, 1319.0F, 0.3F, 0.3F, 0.22F});
        return;
    }
    if ((events & Wrong) != 0) {
        _wrong_left = NewsSeconds;
        _flash_time = 0.0F;
        audio::play_effect({EffectShape::Square, 160.0F, 110.0F, 0.3F, 0.3F, 0.0F});
        duo::feel::pulse(0.9F);
    } else if ((events & Solved) != 0) {
        _right_left = NewsSeconds;
        _chosen     = 0;
        _flash_time = 0.0F;
        // The button that solved this one must not count for the next one.
        _since = 0.0F;
        audio::play_effect({EffectShape::Triangle, 784.0F, 1175.0F, 0.15F, 0.3F, 0.0F});
    } else if ((events & Right) != 0) {
        audio::play_effect({EffectShape::Triangle, 660.0F, 660.0F, 0.06F, 0.25F, 0.0F});
    } else if ((events & Tick) != 0) {
        const bool last = _bomb.secondsLeft() <= static_cast<float>(LastSeconds);
        audio::play_effect(
            {EffectShape::Triangle, last ? 1320.0F : 990.0F, last ? 1320.0F : 990.0F, 0.02F, last ? 0.3F : 0.1F, 0.0F});
    }
}

void DefuseGame::receive(const duo::Message& message, duo::Line&)
{
    if (_holds || message.size() != 6 || message[0] != Happened || _bomb.over()) {
        return;
    }
    const std::uint8_t events = message[1];
    _bomb.told(message[2], message[3], static_cast<float>(message[4] | message[5] << 8U) / 10.0F);
    happen(events);
    if ((events & (Defused | Exploded)) != 0) {
        _bomb.end((events & Defused) != 0);
    }
}

void DefuseGame::receiveState(const duo::Message& message)
{
    // An older one could undo what was just told.
    if (!_holds && message.size() == 4 && message[0] >= _bomb.stageNumber() && message[1] >= _bomb.mistakes()) {
        _bomb.told(message[0], message[1], static_cast<float>(message[2] | message[3] << 8U) / 10.0F);
    }
}

std::string DefuseGame::result() const
{
    return _bomb.defused() ? clock(_bomb.secondsLeft()) : "Boom!";
}

std::string DefuseGame::summary() const
{
    if (_bomb.defused()) {
        return "Defused, level " + std::to_string(_level + 1);
    }
    return _bomb.mistakes() >= Mistakes ? "Too many mistakes" : "Time is up";
}

/* --------------------------------- Drawing -------------------------------- */

void DefuseGame::drawRim(gfx::Canvas& canvas) const
{
    // One for each part of the bomb on the left, the mistakes on the right.
    for (int index = 0; index < _bomb.stages(); ++index) {
        drawOnRim(canvas, -78.0F + static_cast<float>(index) * 8.0F, index < _bomb.stageNumber() ? Good : White);
    }
    for (int index = 0; index < Mistakes; ++index) {
        drawOnRim(canvas, 78.0F - static_cast<float>(index) * 8.0F, index < _bomb.mistakes() ? Alert : White);
    }
}

void DefuseGame::drawWires(gfx::Canvas& canvas) const
{
    const auto& wires = _bomb.stage().wires;
    for (int index = 0; index < WireCount; ++index) {
        const int y    = WireTop + index * WireEvery;
        const int half = halfWidth(y + (y < Middle ? -WireHalf : WireHalf)) - 6;
        if (index == _chosen) {
            canvas.fillSmoothRoundRect(Middle - half, y - WireHalf, 2 * half, 2 * WireHalf, WireHalf, Unlit);
        }
        const int end = half - WireHalf;
        canvas.fillSmoothRoundRect(Middle - end, y - 5, 2 * end, 10, 5,
                                   colorOf(wires[static_cast<std::size_t>(index)]));
        canvas.fillSmoothCircle(Middle - end, y, 9, Soft);
        canvas.fillSmoothCircle(Middle + end, y, 9, Soft);
    }
}

void DefuseGame::drawKeys(gfx::Canvas& canvas) const
{
    const auto& keys = _bomb.stage().keys;
    for (int index = 0; index < KeyCount; ++index) {
        const int x      = Middle + (index % 2 == 0 ? -KeyAside : KeyAside);
        const int y      = KeyTop + index / 2 * KeyEvery;
        const int left   = x - KeyWidth / 2;
        const int top    = y - KeyHeight / 2;
        const bool down  = (_bomb.keysDown() & (1U << static_cast<unsigned>(index))) != 0;
        const auto color = down ? Good : White;
        if (index == _chosen) {
            canvas.fillSmoothRoundRect(left - 4, top - 4, KeyWidth + 8, KeyHeight + 8, 26, Lit);
        }
        canvas.fillSmoothRoundRect(left, top, KeyWidth, KeyHeight, 22, color);
        drawSymbol(canvas, keys[static_cast<std::size_t>(index)], static_cast<float>(x), static_cast<float>(y), 54.0F,
                   down ? White : Theme.text, color);
    }
}

void DefuseGame::drawLights(gfx::Canvas& canvas) const
{
    const auto& flashes = _bomb.stage().flashes;
    const auto count    = static_cast<float>(flashes.size());
    const float time    = std::fmod(_flash_time, count * (FlashSeconds + DarkSeconds) + PauseSeconds);
    const auto index    = static_cast<std::size_t>(time / (FlashSeconds + DarkSeconds));
    const bool lit =
        index < flashes.size() && time - static_cast<float>(index) * (FlashSeconds + DarkSeconds) < FlashSeconds;
    constexpr int Y = 82;
    canvas.fillSmoothCircle(Middle, Y, 50, Unlit);
    canvas.fillSmoothCircle(Middle, Y, 44, lit ? colorOf(flashes[index]) : Dark);
    if (lit) {
        canvas.fillSmoothCircle(Middle - 17, Y - 19, 8, White);
        write(canvas, nameOf(flashes[index]), Middle, Y + 6, HeaderFont,
              flashes[index] == Color::Yellow ? Theme.text : White, colorOf(flashes[index]));
    }
    // How many there are, and those already answered.
    const int left = Middle - (static_cast<int>(flashes.size()) - 1) * 11;
    for (int place = 0; place < static_cast<int>(flashes.size()); ++place) {
        canvas.fillSmoothCircle(left + place * 22, 146, 6, place < _bomb.answered() ? Good : Unlit);
    }
    // Where a finger is one of the three buttons.
    const auto button = [&canvas](int x, int width, Button name) {
        canvas.fillSmoothRoundRect(x, 161, width, 38, 16, White);
        write(canvas, ::nameOf(name), x + width / 2, 180, SmallFont, Theme.text, White);
    };
    button(-3, 57, Button::Left);
    button(62, 116, Button::Ok);
    button(186, 57, Button::Right);
}

void DefuseGame::drawDial(gfx::Canvas& canvas) const
{
    const auto& stage   = _bomb.stage();
    const char letter[] = {static_cast<char>('A' + stage.letter), 0};
    canvas.fillSmoothRoundRect(22, 34, 76, 64, 18, White);
    write(canvas, letter, 60, 66, LargeFont, Theme.text, White);
    for (int lamp = 0; lamp < LampCount; ++lamp) {
        canvas.fillSmoothCircle(132 + lamp * 36, 66, 14, lamp < stage.lamps ? Lit : Unlit);
    }
    canvas.fillSmoothRoundRect(-6, 116, 252, 68, 24, Unlit);
    canvas.fillSmoothRoundRect(80, 110, 80, 80, 20, White);
    write(canvas, std::to_string(_chosen).c_str(), Middle, 150, LargeFont, Theme.text, White);
    write(canvas, std::to_string((_chosen + 9) % 10).c_str(), 34, 150, TitleFont, Pale, Unlit);
    write(canvas, std::to_string((_chosen + 1) % 10).c_str(), 206, 150, TitleFont, Pale, Unlit);
}

void DefuseGame::drawBomb(gfx::Canvas& canvas) const
{
    const auto edge = _wrong_left > 0.0F ? Alert : (_right_left > 0.0F ? Good : Theme.text);
    gfx::fillDiscs(canvas, Middle, Middle, Theme.background, {{EdgeRadius, edge}, {CaseRadius, Case}});
    drawRim(canvas);
    const bool last = _bomb.secondsLeft() <= static_cast<float>(LastSeconds);
    canvas.fillSmoothRoundRect(Middle - 42, -14, 84, 36, 12, Dark);
    write(canvas, clock(_bomb.secondsLeft()).c_str(), Middle, 4, TitleFont, last ? Warning : Lit, Dark);
    const char* action = nullptr;
    switch (_bomb.stage().kind) {
        case Kind::Wires:
            drawWires(canvas);
            action = "Cut";
            break;
        case Kind::Symbols:
            drawKeys(canvas);
            action = "Press";
            break;
        case Kind::Lights:
            drawLights(canvas);
            break;
        case Kind::Dial:
            drawDial(canvas);
            action = "Set";
            break;
    }
    if (_wrong_left > 0.0F) {
        write(canvas, "Wrong, 10 seconds less", Middle, LowestText, SmallFont, Warning, Case);
    } else if (action == nullptr) {
        write(canvas, "Which one for each?", Middle, LowestText, SmallFont, Pale, Case);
    } else {
        // A tap here does it, for who has chosen with the two buttons.
        canvas.fillSmoothRoundRect(Middle - 54, LowestText - 15, 108, 32, 16, Theme.accent);
        write(canvas, action, Middle, LowestText + 1, SmallFont, White, Theme.accent);
    }
}

void DefuseGame::drawPage(gfx::Canvas& canvas) const
{
    const auto& manual = _bomb.manual();
    const bool last    = _bomb.secondsLeft() <= static_cast<float>(LastSeconds);
    gfx::fillDiscs(canvas, Middle, Middle, Theme.background, {{EdgeRadius, Theme.surface}});
    drawRim(canvas);
    write(canvas, clock(_bomb.secondsLeft()).c_str(), Middle, -8, HeaderFont, last ? Alert : Theme.text, Theme.surface);
    const auto title = [&canvas](const char* text) {
        write(canvas, text, Middle, 17, SmallFont, Theme.accent, Theme.surface);
    };
    const auto row = [&canvas](int y, int height, int width) {
        canvas.fillSmoothRoundRect(Middle - width / 2, y - height / 2, width, height, std::min(20, height / 2),
                                   Theme.background);
    };
    switch (static_cast<Kind>(_page)) {
        case Kind::Wires:
            title("Wires: the first true rule");
            for (int index = 0; index < static_cast<int>(manual.wires.size()); ++index) {
                const auto& rule = manual.wires[static_cast<std::size_t>(index)];
                const int y      = 53 + index * 45;
                row(y, 42, 216);
                write(canvas, rule.condition().c_str(), Middle, y - 9, SmallFont, Theme.secondary, Theme.background);
                write(canvas, rule.action().c_str(), Middle, y + 10, HeaderFont, Theme.text, Theme.background);
            }
            break;
        case Kind::Symbols:
            title("Symbols: row with all four");
            for (int line = 0; line < RowCount; ++line) {
                const int y = 62 + line * 57;
                row(y, 51, 250);
                for (int place = 0; place < RowLength; ++place) {
                    drawSymbol(canvas, manual.rows[static_cast<std::size_t>(line)][static_cast<std::size_t>(place)],
                               20.0F + static_cast<float>(place) * 40.0F, static_cast<float>(y), 34.0F, Theme.text,
                               Theme.background);
                }
            }
            break;
        case Kind::Lights:
            title("Lights: a button for each");
            for (int index = 0; index < LightColors; ++index) {
                const int y      = 55 + index * 43;
                const auto color = static_cast<Color>(index);
                canvas.fillSmoothCircle(24, y, 15, colorOf(color));
                write(canvas, nameOf(color), 50, y, HeaderFont, Theme.text, Theme.surface,
                      lgfx::textdatum_t::middle_left);
                canvas.fillSmoothRoundRect(136, y - 17, 96, 34, 17, Theme.background);
                write(canvas, ::nameOf(manual.lights[static_cast<std::size_t>(index)]), 184, y, HeaderFont, Theme.text,
                      Theme.background);
            }
            break;
        case Kind::Dial:
            title("Dial: letter and lamps lit");
            for (int lamps = 0; lamps < LampCount; ++lamps) {
                for (int lamp = 0; lamp <= lamps; ++lamp) {
                    canvas.fillSmoothCircle(84 + lamps * 62 + lamp * 16 - lamps * 8, 44, 6, Lit);
                }
            }
            for (int letter = 0; letter < LetterCount; ++letter) {
                const int y        = 80 + letter * 50;
                const char name[2] = {static_cast<char>('A' + letter), 0};
                write(canvas, name, 28, y, LargeFont, Theme.accent, Theme.surface);
                for (int lamps = 0; lamps < LampCount; ++lamps) {
                    const int x = 84 + lamps * 62;
                    canvas.fillSmoothRoundRect(x - 26, y - 21, 52, 42, 14, Theme.background);
                    write(canvas,
                          std::to_string(manual.dial[static_cast<std::size_t>(letter)][static_cast<std::size_t>(lamps)])
                              .c_str(),
                          x, y, TitleFont, Theme.text, Theme.background);
                }
            }
            break;
    }
    for (int page = 0; page < KindCount; ++page) {
        const bool here = page == _page;
        canvas.fillSmoothRoundRect(Middle - 33 + page * 18 - (here ? 4 : 0), 228, here ? 16 : 8, 8, 4,
                                   here ? Theme.text : Theme.secondary);
    }
}

void DefuseGame::draw(gfx::Canvas& canvas)
{
    _holds ? drawBomb(canvas) : drawPage(canvas);
}

void DefuseGame::drawHint(gfx::Canvas& canvas, float seconds)
{
    if (_holds) {
        canvas.drawWideLine(Middle, 20, Middle + 26, -4, 3.0F, Theme.text);
        canvas.fillDot(Middle + 28.0F, -6.0F, 7.0F + 2.0F * std::sin(seconds * 9.0F), Lit);
        canvas.fillSmoothRoundRect(Middle - 17, 14, 34, 24, 7, Theme.text);
        canvas.fillSmoothCircle(Middle, 92, 64, Theme.text);
        canvas.fillSmoothCircle(Middle, 92, 57, Case);
        canvas.fillSmoothRoundRect(Middle - 42, 72, 84, 40, 11, Dark);
        write(canvas, static_cast<int>(seconds * 2.0F) % 2 == 0 ? "2:30" : "2 30", Middle, 92, TitleFont, Lit, Dark);
        return;
    }
    canvas.fillSmoothRoundRect(Middle - 82, 18, 164, 138, 16, Theme.text);
    canvas.fillSmoothRoundRect(Middle - 74, 26, 71, 122, 9, Theme.surface);
    canvas.fillSmoothRoundRect(Middle + 3, 26, 71, 122, 9, Theme.surface);
    const auto symbol = static_cast<Symbol>(static_cast<int>(seconds / 1.2F) % SymbolCount);
    drawSymbol(canvas, symbol, Middle - 38.5F, 64.0F, 46.0F, Theme.text, Theme.surface);
    for (int line = 0; line < 5; ++line) {
        canvas.fillSmoothRoundRect(Middle + 13, 42 + line * 21, line % 2 == 0 ? 50 : 36, 7, 3, Soft);
        if (line > 2) {
            canvas.fillSmoothRoundRect(Middle - 64, 42 + line * 21, 50, 7, 3, Soft);
        }
    }
}

}  // namespace defuse
