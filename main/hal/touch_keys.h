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
// is there. A finger that moves turns the pages instead: to the left or up is NEXT, to the right or down PREV. A
// screen that scrolls asks for the movement itself with takeDrag(), and follows the finger. No dependency on the
// hardware.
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
    static constexpr int SwipeStart         = 24;
    // A long movement turns more pages.
    static constexpr int SwipeStep = 90;
    // Of a press that is already over when it is known, and of the pause after it: longer than the bounces of a button.
    // The buttons are looked at once for each picture: a slow one must not miss it.
    static constexpr std::uint32_t PulseMs = 24;
    static constexpr int PulseUpdates      = 2;
    // On a screen that scrolls a finger moves things sooner, and becomes a press later.
    static constexpr int DragStart              = 10;
    static constexpr std::uint32_t DragDecideMs = 220;
    // Who scrolls asks for the movement at each picture: after this time nobody does any more.
    static constexpr std::uint32_t FollowMs = 300;
    // The speed is that of the last part of a movement. A finger that stops before it leaves does not throw anything.
    static constexpr std::uint32_t SpeedMs = 90;
    static constexpr std::uint32_t StillMs = 60;

    struct Point {
        int x = 0;
        int y = 0;
    };

    enum class Axis : std::uint8_t { None, Across, Down };

    struct Drag {
        // A finger is on the glass, moving or not.
        bool touched = false;
        // It moves what is on the screen.
        bool held = false;
        // It has just left, with this speed in pixels per second.
        bool released = false;
        float speed   = 0.0F;
        // Since the last time, to the right or down.
        float distance = 0.0F;
    };

    // Movements along this axis are not buttons any more, as long as somebody keeps asking.
    Drag takeDrag(Axis axis, std::uint32_t now)
    {
        _axis        = axis;
        _asked_at    = now;
        Drag drag    = _drag;
        drag.touched = _state != State::Up;
        drag.held    = _state == State::Dragging;
        _drag        = {};
        return drag;
    }
    // The finger that is there only stops what was moving: it is not a press, but it can go on and scroll.
    void catchFinger()
    {
        _caught = _state == State::Deciding;
    }
    bool isDragging() const
    {
        return _state == State::Dragging;
    }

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
        _drag       = {};
        _axis       = Axis::None;
        _tap.reset();
    }

    // Takes the finger, in the picture as it is seen, and gives the buttons that are down.
    std::uint8_t update(bool touched, int x, int y, std::uint32_t now)
    {
        if (_axis != Axis::None && now - _asked_at >= FollowMs) {
            _axis = Axis::None;
            _drag = {};
            // The rest of the movement belongs to nobody.
            _state = _state == State::Dragging ? State::Pressed : _state;
        }
        if (!touched) {
            if (_state == State::Dragging) {
                _drag.released = true;
                _drag.speed    = speed(now);
            } else if (_state == State::Deciding && !_caught) {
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
            _caught     = false;
            if (_immediate) {
                press();
            }
        } else if (_state == State::Deciding) {
            if (_axis != Axis::None && moved(x, y) >= DragStart && isAlong(x, y)) {
                _state      = State::Dragging;
                _drag       = {};
                _place      = along(x, y);
                _passed     = 0;
                _moved_at   = now;
                _marks      = {};
                _marks_used = 0;
                mark(now);
            } else if (moved(x, y) >= SwipeStart) {
                _state = State::Moving;
                turn(x, y);
            } else if (!_caught && now - _started_at >= (_axis == Axis::None ? DecideMs : DragDecideMs)) {
                press();
            }
        } else if (_state == State::Dragging) {
            if (const int place = along(x, y); place != _place) {
                _drag.distance += static_cast<float>(place - _place);
                _passed += place - _place;
                _place    = place;
                _moved_at = now;
                mark(now);
            }
        } else if (_state == State::Moving && moved(x, y) >= SwipeStep) {
            turn(x, y);
        }
        return static_cast<std::uint8_t>(pulse(now) | _held);
    }

private:
    enum class State : std::uint8_t { Up, Deciding, Pressed, Moving, Dragging };

    struct Mark {
        int place        = 0;
        std::uint32_t at = 0;
    };

    int along(int x, int y) const
    {
        return _axis == Axis::Across ? x : y;
    }
    bool isAlong(int x, int y) const
    {
        const bool across = std::abs(x - _start_x) > std::abs(y - _start_y);
        return across == (_axis == Axis::Across);
    }
    void mark(std::uint32_t now)
    {
        _marks[_marks_used++ % _marks.size()] = {_passed, now};
    }
    float speed(std::uint32_t now) const
    {
        if (now - _moved_at >= StillMs) {
            return 0.0F;
        }
        // From the oldest one that is recent enough.
        Mark first{_passed, _moved_at};
        for (std::size_t index = 0; index < _marks_used && index < _marks.size(); ++index) {
            if (_moved_at - _marks[index].at <= SpeedMs && _moved_at - _marks[index].at > _moved_at - first.at) {
                first = _marks[index];
            }
        }
        const std::uint32_t time = _moved_at - first.at;
        return time < 8U ? 0.0F : static_cast<float>(_passed - first.place) * 1000.0F / static_cast<float>(time);
    }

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
    Axis _axis              = Axis::None;
    std::uint32_t _asked_at = 0;
    Drag _drag;
    bool _caught = false;
    int _place   = 0;
    // From the beginning of the movement.
    int _passed             = 0;
    std::uint32_t _moved_at = 0;
    std::array<Mark, 12> _marks{};
    std::size_t _marks_used   = 0;
    std::uint32_t _started_at = 0;
    std::array<std::uint8_t, 4> _queue{};
    std::size_t _waiting    = 0;
    std::uint8_t _pulse     = 0;
    bool _pulse_gone        = true;
    std::uint32_t _pulse_at = 0;
    int _pulse_updates      = 0;
};
