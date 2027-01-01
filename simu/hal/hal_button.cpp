/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"
#include "hal_internal.h"
#include "round_screen.h"

#include <cstdio>
#include <M5GFX.h>

namespace {

constexpr std::uint32_t DebounceMs = 10;

}  // namespace

void Button::update(std::uint32_t now, bool down, bool heldBack)
{
    const bool pressed = down && !heldBack;

    _down         = down;
    _last_update  = now;
    _was_pressed  = false;
    _was_released = false;

    if (_raw_pressed != pressed) {
        _raw_pressed     = pressed;
        _last_raw_change = now;
    }
    // A press counts at once, or it would wait for the next picture. Only what follows may be a bounce.
    if (_pressed == _raw_pressed || now - (_raw_pressed ? _last_change : _last_raw_change) < DebounceMs) {
        return;
    }

    _pressed      = _raw_pressed;
    _last_change  = now;
    _was_pressed  = _pressed;
    _was_released = !_pressed;
}

bool Button::pressedFor(std::uint32_t ms) const
{
    return _pressed && _last_update - _last_change >= ms;
}

void Hal::updateButtonStates()
{
    const std::uint32_t now = millis();
    const auto bit          = [](bool pressed, unsigned place) { return pressed ? 1U << place : 0U; };
    round_screen::Point finger;
    // The mouse. Asleep the touch screen is off.
    const bool touched = !_display_asleep && !_touch_keys.isLocked() && hal::internal::touchRead(finger.x, finger.y);
    finger             = round_screen::toPicture(finger, _display_rotation);
    const unsigned down =
        _touch_keys.update(touched, finger.x, finger.y, now) | bit(_debug_btn_a_pressed || !lgfx::gpio_in(0), 0) |
        bit(_debug_btn_b_pressed || !lgfx::gpio_in(1), 1) | bit(_debug_btn_c_pressed || !lgfx::gpio_in(2), 2);
    const unsigned valid = _wake_guard.filter(static_cast<std::uint8_t>(down), now);
    const bool a         = (valid & 1U) != 0;
    const bool b         = (valid & 2U) != 0;
    const bool c         = (valid & 4U) != 0;
    bool pwr             = _debug_btn_pwr_pressed || !lgfx::gpio_in(3);
    if (_wake_guard.guarding() && pwr) {
        _wake_guard.notice(now);
        pwr = false;
    }
    _any_button_down = pwr || a || b || c || (_touch_keys.isDragging() && !_wake_guard.guarding());
    if (_any_button_down) {
        _busy_at = millis();
    }

    btnPwr.update(now, pwr, _buttons_held_back);
    btnA.update(now, a, _buttons_held_back);
    btnB.update(now, b, _buttons_held_back);
    btnC.update(now, c, _buttons_held_back);
}

void Hal::useTapArea(const TapArea& area, bool follow)
{
    if (area.width <= 0 || area.height <= 0) {
        _touch_keys.setTapArea({0, 0}, {-1, -1});
        return;
    }
    const auto first = round_screen::fromCanvas({area.x, area.y});
    const auto last  = round_screen::fromCanvas({area.x + area.width, area.y + area.height});
    _touch_keys.setTapArea({first.x, first.y}, {last.x - 1, last.y - 1}, follow);
}

std::optional<round_screen::Point> Hal::finger() const
{
    const auto finger = _touch_keys.finger();
    if (!finger.touching || _wake_guard.guarding()) {
        return std::nullopt;
    }
    return round_screen::toCanvas({finger.place.x, finger.place.y});
}

void Hal::lockTouch(bool locked)
{
    _touch_keys.setLocked(locked);
}

std::optional<round_screen::Point> Hal::takeTap()
{
    const auto tap = _touch_keys.takeTap();
    if (!tap || _wake_guard.guarding()) {
        return std::nullopt;
    }
    return round_screen::toCanvas({tap->x, tap->y});
}

TouchKeys::Drag Hal::takeDrag(TouchKeys::Axis axis)
{
    auto drag = _touch_keys.takeDrag(axis, millis());
    if (_wake_guard.guarding()) {
        return {};
    }
    constexpr float Scale = static_cast<float>(round_screen::PictureSize) / round_screen::PanelSize;
    drag.distance *= Scale;
    drag.speed *= Scale;
    return drag;
}
