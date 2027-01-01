/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

namespace common {

// For a screen where only a dot or a ring goes on by itself, as while searching: about 30 pictures a second are enough
// for it, and the processor rests in between. What changed, or moves after a press, is urgent and is drawn at once.
class FrameLimit {
public:
    bool pass(std::uint32_t now, bool urgent)
    {
        if (!urgent && _started && now - _drawn_at < IntervalMs) {
            return false;
        }
        _started  = true;
        _drawn_at = now;
        return true;
    }
    // The next picture is drawn at once.
    void reset()
    {
        _started = false;
    }

private:
    static constexpr std::uint32_t IntervalMs = 33;

    std::uint32_t _drawn_at = 0;
    bool _started           = false;
};

}  // namespace common
