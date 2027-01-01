/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"

#include "hal_internal.h"
#include "round_screen.h"

#include <M5PM1.h>
#include <driver/gpio.h>
#include <utility>

namespace {

constexpr std::uint32_t DebounceMs = 10;
// Each reading takes half a millisecond.
constexpr std::uint32_t PwrPollMs = 25;
// The yellow and the blue one. OK is on the touch screen.
constexpr gpio_num_t PreviousPin = GPIO_NUM_2;
constexpr gpio_num_t NextPin     = GPIO_NUM_1;

std::uint32_t last_pwr_poll = 0;
bool pwr_pressed            = false;
bool pwr_woke               = false;

}  // namespace

namespace hal::internal {

esp_err_t buttonInit()
{
    gpio_config_t config = {};
    config.pin_bit_mask  = (1ULL << PreviousPin) | (1ULL << NextPin);
    config.mode          = GPIO_MODE_INPUT;
    config.pull_up_en    = GPIO_PULLUP_ENABLE;
    config.pull_down_en  = GPIO_PULLDOWN_DISABLE;
    config.intr_type     = GPIO_INTR_DISABLE;
    return gpio_config(&config);
}

void powerButtonWoke()
{
    pwr_woke = true;
}

void buttonsEnableWake()
{
    // One that is down ends the sleep when it goes up: something that keeps it pressed must not keep the device awake.
    for (const auto pin : {PreviousPin, NextPin}) {
        gpio_wakeup_enable(pin, gpio_get_level(pin) == 0 ? GPIO_INTR_HIGH_LEVEL : GPIO_INTR_LOW_LEVEL);
    }
}

}  // namespace hal::internal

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
    if (hal::internal::isDeepResting()) {
        // rest() looks at the red button, and lets the power chip sleep in the meantime.
        pwr_pressed = false;
    } else if (now - last_pwr_poll >= PwrPollMs) {
        last_pwr_poll      = now;
        bool current_state = pwr_pressed;
        auto* device       = hal::internal::pmic();
        if (device != nullptr && device->btnGetState(&current_state) == M5PM1_OK) {
            pwr_pressed = current_state;
        } else {
            pwr_pressed = btnPwr.isPressed();
        }
    }

    _touch_keys.begin(now);
    for (const auto& sample : hal::internal::touchTake(now)) {
        const auto finger = round_screen::toPicture({sample.x, sample.y}, _display_rotation);
        _touch_keys.feed(sample.touched, finger.x, finger.y, sample.at);
    }
    unsigned down = _touch_keys.keys(now);
    down |= gpio_get_level(PreviousPin) == 0 ? TouchKeys::Prev : 0U;
    down |= gpio_get_level(NextPin) == 0 ? TouchKeys::Next : 0U;
    const unsigned valid = _wake_guard.filter(static_cast<std::uint8_t>(down), now);
    const bool a         = (valid & 1U) != 0;
    const bool b         = (valid & 2U) != 0;
    const bool c         = (valid & 4U) != 0;
    bool pwr             = pwr_pressed;
    bool woke            = std::exchange(pwr_woke, false);
    if (_wake_guard.guarding()) {
        // Not even twice: that turns the device off, and it is the power chip that does it.
        if (pwr || woke) {
            _wake_guard.notice(now);
        }
        pwr  = false;
        woke = false;
    }
    _any_button_down = pwr || a || b || c || woke || (_touch_keys.isDragging() && !_wake_guard.guarding());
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
    hal::internal::touchSetLocked(locked);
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
