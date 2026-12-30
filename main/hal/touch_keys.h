/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <optional>

// The touch screen as three more buttons: the left part is PREV, the middle OK, the right NEXT, as long as the finger
// is there. A finger that moves turns the pages instead: to the left or up is NEXT, to the right or down PREV. No
// dependency on the hardware.
class TouchKeys {
public:
    // The same bits as the buttons in WakeGuard.
    static constexpr std::uint8_t Ok   = 1;
    static constexpr std::uint8_t Prev = 2;
    static constexpr std::uint8_t Next = 4;

    static constexpr int Size = 466;
    // Where the middle part begins and ends.
    static constexpr int MiddleStart = 146;
    static constexpr int MiddleEnd   = Size - MiddleStart;
    // A finger that is still for this time is a press.
    static constexpr std::uint32_t DecideMs = 100;
    static constexpr int SwipeStart         = 32;
    // A long movement turns more pages.
    static constexpr int SwipeStep = 90;
    // Of a press that is already over when it is known, and of the pause after it. The buttons are looked at once for
    // each picture: a slow one must not miss it.
    static constexpr std::uint32_t PulseMs = 40;
    static constexpr int PulseUpdates      = 3;

    struct Point {
        int x = 0;
        int y = 0;
    };

    // A press that begins inside is not a button: takeTap() tells where it was. Nothing is inside at first.
    void setTapArea(Point first, Point last)
    {
        if (first.x == _area_first.x && first.y == _area_first.y && last.x == _area_last.x && last.y == _area_last.y) {
            return;
        }
        _area_first = first;
        _area_last  = last;
        _tap.reset();
    }
    std::optional<Point> takeTap()
    {
        const auto tap = _tap;
        _tap.reset();
        return tap;
    }

    // Without movements a press counts at once: for the games.
    void setImmediate(bool immediate)
    {
        _immediate = immediate;
    }

    void reset()
    {
        _state      = State::Up;
        _held       = 0;
        _waiting    = 0;
        _pulse      = 0;
        _pulse_gone = true;
        _tap.reset();
    }

    // Takes the finger, in the picture as it is seen, and gives the buttons that are down.
    std::uint8_t update(bool touched, int x, int y, std::uint32_t now)
    {
        if (!touched) {
            if (_state == State::Deciding) {
                if (_on_area) {
                    _tap = Point{_start_x, _start_y};
                } else {
                    push(keyAt(_start_x));
                }
            }
            _state = State::Up;
            _held  = 0;
        } else if (_state == State::Up) {
            _start_x    = x;
            _start_y    = y;
            _started_at = now;
            _on_area    = onArea(x, y);
            _state      = State::Deciding;
            if (_immediate) {
                press();
            }
        } else if (_state == State::Deciding) {
            if (moved(x, y) >= SwipeStart) {
                _state = State::Moving;
                turn(x, y);
            } else if (now - _started_at >= DecideMs) {
                press();
            }
        } else if (_state == State::Moving && moved(x, y) >= SwipeStep) {
            turn(x, y);
        }
        return static_cast<std::uint8_t>(pulse(now) | _held);
    }

private:
    enum class State : std::uint8_t { Up, Deciding, Pressed, Moving };

    static std::uint8_t keyAt(int x)
    {
        return x < MiddleStart ? Prev : (x < MiddleEnd ? Ok : Next);
    }
    bool onArea(int x, int y) const
    {
        return x >= _area_first.x && x <= _area_last.x && y >= _area_first.y && y <= _area_last.y;
    }
    int moved(int x, int y) const
    {
        const int across = std::abs(x - _start_x);
        const int down   = std::abs(y - _start_y);
        return across > down ? across : down;
    }
    void press()
    {
        _state = State::Pressed;
        if (_on_area) {
            _tap = Point{_start_x, _start_y};
        } else {
            _held = keyAt(_start_x);
        }
    }
    void turn(int x, int y)
    {
        const int across = x - _start_x;
        const int down   = y - _start_y;
        const int way    = std::abs(across) > std::abs(down) ? across : down;
        push(way < 0 ? Next : Prev);
        _start_x = x;
        _start_y = y;
    }
    void push(std::uint8_t key)
    {
        if (_waiting < _queue.size()) {
            _queue[_waiting++] = key;
        }
    }
    std::uint8_t pulse(std::uint32_t now)
    {
        const bool done = now - _pulse_at >= PulseMs && _pulse_updates >= PulseUpdates;
        if (!_pulse_gone && done) {
            // Down, then up for as long.
            if (_pulse != 0) {
                _pulse = 0;
            } else {
                _pulse_gone = true;
            }
            _pulse_at      = now;
            _pulse_updates = 0;
        }
        if (_pulse_gone && _waiting > 0) {
            _pulse = _queue[0];
            --_waiting;
            for (std::size_t index = 0; index < _waiting; ++index) {
                _queue[index] = _queue[index + 1];
            }
            _pulse_gone    = false;
            _pulse_at      = now;
            _pulse_updates = 0;
        }
        ++_pulse_updates;
        return _pulse;
    }

    State _state       = State::Up;
    bool _immediate    = false;
    int _start_x       = 0;
    int _start_y       = 0;
    std::uint8_t _held = 0;
    Point _area_first  = {0, 0};
    Point _area_last   = {-1, -1};
    bool _on_area      = false;
    std::optional<Point> _tap;
    std::uint32_t _started_at = 0;
    std::array<std::uint8_t, 4> _queue{};
    std::size_t _waiting    = 0;
    std::uint8_t _pulse     = 0;
    bool _pulse_gone        = true;
    std::uint32_t _pulse_at = 0;
    int _pulse_updates      = 0;
};
