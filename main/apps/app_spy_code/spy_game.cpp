/*
 * SPDX-FileCopyrightText: 2027 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "spy_game.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/audio/audio.h>
#include <apps/common/duo_game/feel.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/glass.h>
#include <apps/common/motion_game/drawing.h>
#include <assets/assets.h>
#include <cmath>
#include <hal/hal.h>

using audio::EffectShape;
using motion_game::write;

namespace {

constexpr int Middle = 120;
// A look at the codes, and no less than a moment.
constexpr float ShownSeconds = 9.0F;
constexpr float LeastShown   = 1.2F;
constexpr float LastSeconds  = 10.0F;

// The numbers, along the lower rim.
constexpr float KeyRim    = 137.0F;
constexpr float KeyEvery  = 17.0F;
constexpr float KeyRadius = 18.5F;
constexpr float KeyTouch  = 26.0F;

constexpr int PlaceSize  = 33;
constexpr int PlaceEvery = 38;
constexpr int FirstPlace = 30;
constexpr int PlacesY    = 178;
constexpr int HidingY    = 128;
constexpr int ButtonX    = 200;
constexpr int ButtonWide = 68;

constexpr int TriesY      = 2;
constexpr int TryEvery    = 19;
constexpr int ChipX       = 31;
constexpr int ChipEvery   = 18;
constexpr int MyMarksX    = 105;
constexpr int TheirMarksX = 163;
constexpr int HeaderY     = -20;

constexpr std::uint32_t White     = 0xFFFFFF;
constexpr std::uint32_t Right     = 0x3FA66B;
constexpr std::uint32_t Elsewhere = 0xF2B134;
constexpr std::uint32_t Empty     = 0xBCC2DB;
constexpr std::uint32_t Alert     = 0xE0705A;
constexpr std::uint32_t Mine      = 0x5B8FDC;

// Each number has a color, so that a code is seen at once.
constexpr std::uint32_t Inks[] = {0xE0705A, 0xD9952B, 0x4FA36C, 0x4D8FD1, 0x8A6BC9, 0x5B6480};

const lgfx::LVGLFont TinyFont{&font_noto_sans_semibold_14};
const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont HeaderFont{&font_noto_sans_semibold_20};
const lgfx::LVGLFont TitleFont{&font_noto_sans_semibold_24};

std::uint32_t inkOf(int number)
{
    return Inks[std::clamp(number, 1, spy_code::Numbers) - 1];
}

struct Spot {
    float x;
    float y;
};

Spot keyOf(int number)
{
    const float angle = (static_cast<float>(number) - 3.5F) * KeyEvery * 0.01745329F;
    return {Middle + std::sin(angle) * KeyRim, Middle + std::cos(angle) * KeyRim};
}

void drawNumber(gfx::Canvas& canvas, int x, int y, int size, int number, const lgfx::LVGLFont& font)
{
    const std::uint32_t color = inkOf(number);
    canvas.fillSmoothRoundRect(x - size / 2, y - size / 2, size, size, size / 3, color);
    write(canvas, std::to_string(number).c_str(), x, y, font, White, color);
}

// Full for the right ones, a ring for those in another place.
void drawMarks(gfx::Canvas& canvas, int x, int y, int every, float radius, const spy_code::Answer& answer,
               std::uint32_t background)
{
    for (int index = 0; index < static_cast<int>(spy_code::Places); ++index) {
        const auto at = static_cast<float>(x + index * every);
        if (index < answer.right) {
            canvas.fillDot(at, static_cast<float>(y), radius, Right);
        } else if (index < answer.right + answer.elsewhere) {
            canvas.fillDot(at, static_cast<float>(y), radius, Elsewhere);
            canvas.fillDot(at, static_cast<float>(y), radius * 0.5F, background);
        } else {
            canvas.fillDot(at, static_cast<float>(y), radius * 0.45F, Empty);
        }
    }
}

std::string triesText(std::size_t count)
{
    return std::to_string(count) + (count == 1 ? " try" : " tries");
}

}  // namespace

namespace spy_code {

void SpyGame::start(const duo::Round&, std::uint32_t)
{
    _rules.start();
    _dial  = {};
    _place = 0;
    _since = 0.0F;
    _time  = 0.0F;
}

bool SpyGame::complete() const
{
    return std::all_of(_dial.begin(), _dial.end(), [](std::uint8_t number) { return number != 0; });
}

duo::Outcome SpyGame::outcome() const
{
    switch (_rules.end()) {
        case End::Won:
            return duo::Outcome::Won;
        case End::Lost:
            return duo::Outcome::Lost;
        default:
            return duo::Outcome::Together;
    }
}

std::string SpyGame::result() const
{
    return _rules.mine().opened() ? triesText(_rules.mine().count) : (_rules.their().opened() ? "Too late" : "Locked");
}

std::string SpyGame::summary() const
{
    return "Nobody is better";
}

void SpyGame::happen(std::uint8_t events)
{
    if (events == 0) {
        return;
    }
    _since = 0.0F;
    if ((events & Hidden) != 0) {
        audio::play_effect({EffectShape::Noise, 900.0F, 300.0F, 0.12F, 0.35F, 0.0F});
        audio::play_effect({EffectShape::Square, 180.0F, 120.0F, 0.1F, 0.3F, 0.1F});
        _dial  = {};
        _place = 0;
    }
    if ((events & Begun) != 0) {
        audio::play_effect({EffectShape::Triangle, 523.0F, 523.0F, 0.08F, 0.25F, 0.15F});
        audio::play_effect({EffectShape::Triangle, 784.0F, 784.0F, 0.12F, 0.25F, 0.25F});
        duo::feel::pulse(0.4F);
    }
    if ((events & IOpened) != 0) {
        for (int note = 0; note < 3; ++note) {
            const float tone = 523.0F * std::pow(1.26F, static_cast<float>(note));
            audio::play_effect({EffectShape::Triangle, tone, tone, 0.14F, 0.3F, static_cast<float>(note) * 0.11F});
        }
        duo::feel::pulse(1.0F);
    } else if ((events & Tried) != 0) {
        // A click for each number that is right, a softer one for those in another place.
        const auto& answer = _rules.mine().tries[_rules.mine().count - 1].answer;
        for (int mark = 0; mark < answer.right + answer.elsewhere; ++mark) {
            const float tone = mark < answer.right ? 1319.0F : 740.0F;
            audio::play_effect({EffectShape::Triangle, tone, tone, 0.07F, 0.28F, static_cast<float>(mark) * 0.12F});
        }
        if (answer.right + answer.elsewhere == 0) {
            audio::play_effect({EffectShape::Square, 196.0F, 147.0F, 0.2F, 0.25F, 0.0F});
        }
        _place = 0;
    }
    if ((events & TheyOpened) != 0) {
        audio::play_effect({EffectShape::Square, 330.0F, 165.0F, 0.4F, 0.3F, 0.0F});
        duo::feel::pulse(1.0F);
    } else if ((events & TheyTried) != 0) {
        audio::play_effect({EffectShape::Noise, 1500.0F, 1100.0F, 0.04F, 0.2F, 0.0F});
        duo::feel::pulse(0.25F);
    }
}

void SpyGame::put(int number)
{
    if (_place >= Places) {
        _place = 0;
    }
    _dial[_place] = static_cast<std::uint8_t>(number);
    ++_place;
    audio::play_effect({EffectShape::Triangle, 620.0F + 60.0F * static_cast<float>(number),
                        620.0F + 60.0F * static_cast<float>(number), 0.05F, 0.25F, 0.0F});
}

void SpyGame::confirm()
{
    if (!complete()) {
        audio::play_ui_sfx(audio::UiSfx::Boundary);
        // To the first that is empty.
        _place = static_cast<std::size_t>(std::find(_dial.begin(), _dial.end(), std::uint8_t{0}) - _dial.begin());
        return;
    }
    happen(_rules.enter(_dial));
}

void SpyGame::touch()
{
    GetHAL().useTapArea({glass::First, glass::First, glass::Size, glass::Size});
    const auto tap = GetHAL().takeTap();
    if (!tap) {
        return;
    }
    if (_rules.phase() == Phase::Shown) {
        if (_since > LeastShown) {
            _rules.finish();
        }
        return;
    }
    if (!entering()) {
        return;
    }
    const auto x = static_cast<float>(tap->x);
    const auto y = static_cast<float>(tap->y);
    int nearest  = 0;
    float least  = KeyTouch;
    for (int number = 1; number <= Numbers; ++number) {
        const Spot key = keyOf(number);
        if (const float away = std::hypot(x - key.x, y - key.y); away < least) {
            least   = away;
            nearest = number;
        }
    }
    if (nearest != 0) {
        put(nearest);
        return;
    }
    const int row = _rules.phase() == Phase::Hiding ? HidingY : PlacesY;
    if (std::abs(tap->y - row) > PlaceSize / 2 + 9) {
        return;
    }
    if (tap->x >= ButtonX - ButtonWide / 2 - 3) {
        confirm();
    } else if (tap->x >= FirstPlace - PlaceEvery / 2) {
        _place = static_cast<std::size_t>(
            std::min((tap->x - FirstPlace + PlaceEvery / 2) / PlaceEvery, static_cast<int>(Places) - 1));
        audio::play_ui_sfx(audio::UiSfx::Navigate);
    }
}

void SpyGame::step(const duo::Controls& controls, duo::Line& line)
{
    constexpr float Seconds = duo::StepSeconds;
    _time += Seconds;
    _since += Seconds;
    touch();
    if (_rules.phase() == Phase::Shown && _since >= ShownSeconds) {
        _rules.finish();
    }
    if (entering()) {
        if (controls.previous || controls.next) {
            const int change = controls.next ? 1 : -1;
            if (_place >= Places) {
                // Out of the button, back to the numbers.
                _place = controls.next ? 0 : Places - 1;
            } else {
                const int now = _dial[_place];
                _dial[_place] = static_cast<std::uint8_t>(now == 0 ? (change > 0 ? 1 : Numbers)
                                                                   : (now - 1 + change + Numbers) % Numbers + 1);
            }
            audio::play_ui_sfx(audio::UiSfx::Navigate);
        } else if (controls.ok) {
            if (_place < Places && _dial[_place] != 0) {
                ++_place;
                audio::play_ui_sfx(audio::UiSfx::Navigate);
            } else {
                confirm();
            }
        }
        // What was not chosen in time counts as a one.
        Code dial = _dial;
        std::replace(dial.begin(), dial.end(), std::uint8_t{0}, std::uint8_t{1});
        const float before = _rules.timeLeft() * TrySeconds;
        happen(_rules.step(dial, Seconds));
        const float after = _rules.timeLeft() * TrySeconds;
        if (_rules.phase() == Phase::Trying && after < LastSeconds && std::ceil(after) != std::ceil(before)) {
            audio::play_effect({EffectShape::Square, 880.0F, 880.0F, 0.04F, 0.15F, 0.0F});
        }
    }
    while (auto news = _rules.takeNews()) {
        line.send(std::move(*news));
    }
}

void SpyGame::receive(const duo::Message& message, duo::Line&)
{
    happen(_rules.receive(message));
}

/* --------------------------------- Drawing -------------------------------- */

void SpyGame::drawKeys(gfx::Canvas& canvas) const
{
    for (int number = 1; number <= Numbers; ++number) {
        const Spot key = keyOf(number);
        canvas.fillDot(key.x, key.y, KeyRadius, inkOf(number));
        write(canvas, std::to_string(number).c_str(), static_cast<int>(std::lround(key.x)),
              static_cast<int>(std::lround(key.y)), TitleFont, White, inkOf(number));
    }
}

void SpyGame::drawPlaces(gfx::Canvas& canvas, int y) const
{
    for (std::size_t place = 0; place < Places; ++place) {
        const int x = FirstPlace + static_cast<int>(place) * PlaceEvery;
        if (place == _place) {
            canvas.fillSmoothRoundRect(x - PlaceSize / 2 - 3, y - PlaceSize / 2 - 3, PlaceSize + 6, PlaceSize + 6, 14,
                                       Theme.text);
        }
        if (_dial[place] != 0) {
            drawNumber(canvas, x, y, PlaceSize, _dial[place], HeaderFont);
        } else {
            canvas.fillSmoothRoundRect(x - PlaceSize / 2, y - PlaceSize / 2, PlaceSize, PlaceSize, 11, Theme.surface);
        }
    }
    const bool ready          = complete();
    const std::uint32_t color = ready ? Theme.accent : Empty;
    if (_place >= Places) {
        canvas.fillSmoothRoundRect(ButtonX - ButtonWide / 2 - 3, y - PlaceSize / 2 - 3, ButtonWide + 6, PlaceSize + 6,
                                   19, Theme.text);
    }
    canvas.fillSmoothRoundRect(ButtonX - ButtonWide / 2, y - PlaceSize / 2, ButtonWide, PlaceSize, 16, color);
    write(canvas, _rules.phase() == Phase::Hiding ? "Hide" : "Try", ButtonX, y, HeaderFont, White, color);
}

void SpyGame::drawTries(gfx::Canvas& canvas) const
{
    const auto& mine  = _rules.mine();
    const auto& their = _rules.their();
    write(canvas, "You", 78, HeaderY, SmallFont, Mine, Theme.background);
    write(canvas, "They", 170, HeaderY, SmallFont, Alert, Theme.background);
    // After one has opened the other needs no more tries than that.
    const std::size_t my_rows    = mine.count + _rules.triesLeft();
    const std::size_t their_rows = their.opened() ? their.count : (mine.opened() ? mine.count : MostTries);
    for (std::size_t row = 0; row < MostTries; ++row) {
        const int y = TriesY + static_cast<int>(row) * TryEvery;
        if (row < mine.count) {
            for (std::size_t place = 0; place < Places; ++place) {
                drawNumber(canvas, ChipX + static_cast<int>(place) * ChipEvery, y, 16, mine.tries[row].code[place],
                           TinyFont);
            }
            drawMarks(canvas, MyMarksX, y, 10, 4.2F, mine.tries[row].answer, Theme.background);
        } else if (row < my_rows) {
            for (std::size_t place = 0; place < Places; ++place) {
                canvas.fillDot(static_cast<float>(ChipX + static_cast<int>(place) * ChipEvery), static_cast<float>(y),
                               2.5F, Empty);
            }
        }
        if (row < their.count) {
            drawMarks(canvas, TheirMarksX, y, 12, 5.0F, their.tries[row].answer, Theme.background);
        } else if (row < their_rows) {
            drawMarks(canvas, TheirMarksX, y, 12, 5.0F, {}, Theme.background);
        }
    }
    canvas.fillSmoothRoundRect(147, -8, 2, TryEvery * static_cast<int>(MostTries) + 6, 1, Empty);
}

void SpyGame::drawClock(gfx::Canvas& canvas) const
{
    // Along the upper rim, shorter and shorter.
    const float left  = _rules.timeLeft();
    const float turn  = 82.0F * left;
    const float whole = _rules.phase() == Phase::Hiding ? HideSeconds : TrySeconds;
    const bool ending = left * whole < LastSeconds;
    const auto outer  = static_cast<int>(glass::Radius) - 2;
    canvas.fillArc(Middle, Middle, outer, outer - 4, 188.0F, 352.0F, Empty);
    canvas.fillArc(Middle, Middle, outer, outer - 4, 270.0F - turn, 270.0F + turn, ending ? Alert : Theme.accent);
}

void SpyGame::drawCodes(gfx::Canvas& canvas) const
{
    const char* title  = "Both safes are closed";
    const bool as_many = _rules.mine().opened() && _rules.mine().count == _rules.their().count;
    if (_rules.end() == End::Won) {
        title = as_many && _rules.their().opened() ? "You were quicker" : "You opened it";
    } else if (_rules.end() == End::Lost) {
        title = as_many ? "They were quicker" : (_rules.mine().opened() ? "They did it better" : "They opened yours");
    } else if (_rules.mine().opened()) {
        title = "At the same time";
    }
    write(canvas, title, Middle, 8, TitleFont, Theme.text, Theme.background);
    const auto code = [&](int y, const char* name, const Code& numbers, const Side& side, std::uint32_t color) {
        canvas.fillSmoothRoundRect(4, y - 42, 232, 88, 26, Theme.surface);
        write(canvas, name, Middle, y - 24, SmallFont, color, Theme.surface);
        for (std::size_t place = 0; place < Places; ++place) {
            drawNumber(canvas, 36 + static_cast<int>(place) * 32, y + 12, 29, numbers[place], HeaderFont);
        }
        write(canvas, side.opened() ? triesText(side.count).c_str() : "Closed", 192, y + 12, SmallFont,
              side.opened() ? Right : Theme.secondary, Theme.surface);
    };
    code(78, "Their code", _rules.theirSecret(), _rules.mine(), Mine);
    code(176, "Your code", _rules.secret(), _rules.their(), Alert);
}

void SpyGame::draw(gfx::Canvas& canvas)
{
    canvas.fillScreen(Theme.background);
    switch (_rules.phase()) {
        case Phase::Hiding:
            write(canvas, "Hide your code", Middle, 40, TitleFont, Theme.text, Theme.background);
            write(canvas, "Four numbers, also twice", Middle, 74, SmallFont, Theme.secondary, Theme.background);
            drawPlaces(canvas, HidingY);
            drawKeys(canvas);
            drawClock(canvas);
            break;
        case Phase::Waiting: {
            write(canvas, "Your code is hidden", Middle, 62, HeaderFont, Theme.text, Theme.background);
            for (std::size_t place = 0; place < Places; ++place) {
                drawNumber(canvas, Middle - 60 + static_cast<int>(place) * 40, 112, 34, _rules.secret()[place],
                           HeaderFont);
            }
            const std::string dots(1 + static_cast<std::size_t>(_time * 2.5F) % 3U, '.');
            write(canvas, ("They are choosing" + dots).c_str(), 50, 168, SmallFont, Theme.secondary, Theme.background,
                  lgfx::textdatum_t::middle_left);
            break;
        }
        case Phase::Trying:
            drawTries(canvas);
            drawPlaces(canvas, PlacesY);
            drawKeys(canvas);
            drawClock(canvas);
            break;
        case Phase::Done: {
            drawTries(canvas);
            const bool open = _rules.mine().opened();
            canvas.fillSmoothRoundRect(6, 162, 228, 60, 26, Theme.surface);
            write(canvas, open ? "Open!" : "No more tries", Middle, 180, HeaderFont, open ? Right : Theme.text,
                  Theme.surface);
            write(canvas, "They are still trying", Middle, 204, SmallFont, Theme.secondary, Theme.surface);
            break;
        }
        case Phase::Shown:
        case Phase::Over:
            drawCodes(canvas);
            break;
    }
}

void SpyGame::drawHint(gfx::Canvas& canvas, float seconds)
{
    // Three tries, one after the other.
    constexpr Code Secret  = {3, 1, 5, 2};
    constexpr Code Tries[] = {{1, 1, 2, 2}, {3, 1, 2, 4}, {3, 1, 5, 2}};
    const int seen         = static_cast<int>(std::fmod(seconds, 4.8F) / 1.1F);
    for (int row = 0; row < 3; ++row) {
        const int y = 30 + row * 34;
        for (std::size_t place = 0; place < Places; ++place) {
            const int x = 40 + static_cast<int>(place) * 32;
            if (row < seen) {
                drawNumber(canvas, x, y, 28, Tries[row][place], HeaderFont);
            } else {
                canvas.fillSmoothRoundRect(x - 14, y - 14, 28, 28, 9, Empty);
            }
        }
        drawMarks(canvas, 172, y, 14, 5.5F, row < seen ? compare(Secret, Tries[row]) : Answer{}, Theme.background);
    }
    canvas.fillDot(38.0F, 136.0F, 5.5F, Right);
    write(canvas, "right", 50, 136, SmallFont, Theme.text, Theme.background, lgfx::textdatum_t::middle_left);
    canvas.fillDot(106.0F, 136.0F, 5.5F, Elsewhere);
    canvas.fillDot(106.0F, 136.0F, 2.75F, Theme.background);
    write(canvas, "in another place", 118, 136, SmallFont, Theme.text, Theme.background,
          lgfx::textdatum_t::middle_left);
}

}  // namespace spy_code
