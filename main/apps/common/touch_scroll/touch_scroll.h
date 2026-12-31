/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <hal/touch_keys.h>

namespace view {

// A long page under a finger: it goes with it, goes on by itself when the finger leaves it moving, and comes back from
// beyond its ends. Lengths in the coordinates of the canvas.
class TouchScroll {
public:
    static constexpr float SlowDownSeconds = 0.32F;
    static constexpr float ReturnSeconds   = 0.07F;
    // Beyond the ends.
    static constexpr float LongestPull  = 34.0F;
    static constexpr float SlowestSpeed = 30.0F;
    // Slower than this it looks still, and a finger presses instead of stopping it.
    static constexpr float CaughtSpeed = 90.0F;
    static constexpr float FastestSpeed = 2600.0F;

    enum class Event : std::uint8_t { None, Moved, Caught };

    // With where the page is now, and where it ends. Moved: position() is the new place. Caught: a finger stopped it, and
    // that is not a press.
    Event update(const TouchKeys::Drag& drag, float place, float length, std::uint32_t now)
    {
        const float seconds = std::min(static_cast<float>(now - _last) / 1000.0F, 0.1F);
        _last               = now;
        if (drag.held || drag.released) {
            if (_state != State::Held) {
                _state    = State::Held;
                _position = place;
            }
            _position -= drag.distance;
            if (drag.released) {
                _state = State::Free;
                _speed = std::clamp(-drag.speed, -FastestSpeed, FastestSpeed);
            }
            _shown = pulled(length);
            if (_state == State::Free) {
                _position = _shown;
            }
            return Event::Moved;
        }
        if (_state == State::Held) {
            // Whoever had the finger was not asked for a while.
            _state    = State::Free;
            _speed    = 0.0F;
            _position = _shown;
        }
        if (_state != State::Free) {
            return Event::None;
        }
        if (drag.touched && std::abs(_speed) > CaughtSpeed) {
            _speed = 0.0F;
            return Event::Caught;
        }
        const float end = std::clamp(_position, 0.0F, length);
        if (_position != end) {
            // Beyond an end it stops soon and comes back.
            _speed *= std::exp(-seconds / (SlowDownSeconds / 6.0F));
            _position = end + (_position - end) * std::exp(-seconds / ReturnSeconds) + _speed * seconds;
            _position = std::clamp(_position, -LongestPull, length + LongestPull);
            if (std::abs(_position - end) < 0.5F && std::abs(_speed) < 60.0F) {
                _position = end;
                _speed    = 0.0F;
            }
        } else {
            _position += _speed * seconds;
            _speed *= std::exp(-seconds / SlowDownSeconds);
        }
        _shown = _position;
        if (std::abs(_speed) < SlowestSpeed && _position == std::clamp(_position, 0.0F, length)) {
            _state = State::Idle;
        }
        return Event::Moved;
    }

    // A button takes over.
    void stop()
    {
        _state = State::Idle;
        _speed = 0.0F;
    }
    bool isActive() const
    {
        return _state != State::Idle;
    }
    float position() const
    {
        return _shown;
    }

private:
    enum class State : std::uint8_t { Idle, Held, Free };

    // The more it is pulled beyond an end, the less it moves.
    float pulled(float length) const
    {
        const float end  = std::clamp(_position, 0.0F, length);
        const float over = _position - end;
        return end + LongestPull * over / (std::abs(over) + 2.0F * LongestPull);
    }

    State _state        = State::Idle;
    float _position     = 0.0F;
    float _shown        = 0.0F;
    float _speed        = 0.0F;
    std::uint32_t _last = 0;
};

// The rows of a list while a finger scrolls it: the selector goes from the first to the last one with the page, so that
// each row can be reached and is always in sight.
struct ScrolledRows {
    // Centers of the first and of the last row on the page.
    float first = 0.0F;
    float last  = 0.0F;
    // How far the page itself can go. Nothing when all the rows are in sight.
    float page = 0.0F;

    // Of the finger, from the first row to the last one.
    float length() const
    {
        return std::max(page, (last - first) / 2.0F);
    }
    float pageAt(float position) const
    {
        const float whole = length();
        const float inner = std::clamp(position, 0.0F, whole);
        return (whole <= 0.0F ? 0.0F : inner / whole * page) + (position - inner);
    }
    // Where the finger starts from.
    float positionOf(float page_place, float selected_center) const
    {
        if (page > 0.0F) {
            return std::clamp(page_place / page, 0.0F, 1.0F) * length();
        }
        return last > first ? std::clamp((selected_center - first) / (last - first), 0.0F, 1.0F) * length() : 0.0F;
    }
    float centerAt(float position) const
    {
        const float whole = length();
        return whole <= 0.0F ? first : first + std::clamp(position / whole, 0.0F, 1.0F) * (last - first);
    }
};

}  // namespace view
