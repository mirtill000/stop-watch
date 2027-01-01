/*
 * SPDX-FileCopyrightText: 2027 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// What the touch chip told since the last picture, in order. When there is no more room the newest readings take the
// place of each other, but a finger that came or went is never lost for that. Not protected: who uses it from two tasks
// has a lock. No dependency on the hardware.
struct TouchSample {
    bool touched     = false;
    int x            = 0;
    int y            = 0;
    std::uint32_t at = 0;
};

class TouchSamples {
public:
    static constexpr std::size_t Capacity = 32;

    void add(const TouchSample& sample)
    {
        if (_count == Capacity) {
            if (_samples[_count - 1].touched == sample.touched) {
                _samples[_count - 1] = sample;
                return;
            }
            for (std::size_t index = 1; index < _count; ++index) {
                _samples[index - 1] = _samples[index];
            }
            --_count;
        }
        _samples[_count++] = sample;
    }
    void clear()
    {
        _count = 0;
    }
    const TouchSample* begin() const
    {
        return _samples.data();
    }
    const TouchSample* end() const
    {
        return _samples.data() + _count;
    }
    std::size_t size() const
    {
        return _count;
    }

private:
    std::array<TouchSample, Capacity> _samples{};
    std::size_t _count = 0;
};
