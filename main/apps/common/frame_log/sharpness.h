/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

namespace frame_log {

// A game is drawn with the pixels of the panel, until it turns out to be too slow: then with fewer, enlarged, while it
// is played. It is remembered until the device starts again. Titles and instructions are always sharp.
class Sharpness {
public:
    // Less than 30 pictures a second, in most of them.
    static constexpr std::uint32_t SlowMs = 34;
    static constexpr int Counted          = 60;

    bool sharp(bool playing) const
    {
        return !playing || !_slow;
    }

    // A round begins: the first picture also lays out the canvas.
    void begin()
    {
        _pictures      = 0;
        _slow_pictures = 0;
        _skip          = true;
    }

    // Time from one picture to the next. True when the game has just turned out to be slow.
    bool add(std::uint32_t milliseconds)
    {
        if (_skip || _slow) {
            _skip = false;
            return false;
        }
        ++_pictures;
        _slow_pictures += milliseconds >= SlowMs ? 1 : 0;
        if (_pictures < Counted) {
            return false;
        }
        _slow          = 2 * _slow_pictures > _pictures;
        _pictures      = 0;
        _slow_pictures = 0;
        return _slow;
    }

private:
    int _pictures      = 0;
    int _slow_pictures = 0;
    bool _skip         = true;
    bool _slow         = false;
};

}  // namespace frame_log
