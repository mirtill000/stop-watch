/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "feel.h"

#include <algorithm>
#include <apps/common/haptics/haptics.h>
#include <cmath>
#include <hal/hal.h>

namespace duo::feel {

namespace {

// The motor is only on or off: a stronger pulse is a longer one.
constexpr float ShortestMs = 20.0F;
constexpr float LongestMs  = 200.0F;
// A click far from the number: nothing to feel.
constexpr float Weakest = 0.1F;

std::uint32_t busy_until = 0;
bool busy                = false;

}  // namespace

void pulse(float strength)
{
    const float part = std::clamp(strength, 0.0F, 1.0F);
    if (part < Weakest) {
        return;
    }
    const std::uint32_t now = GetHAL().millis();
    const auto length = static_cast<std::uint32_t>(std::lround(ShortestMs + (LongestMs - ShortestMs) * part * part));
    const std::uint32_t ends = now + length;
    // A weak one must not cut a strong one short.
    if (busy && static_cast<std::int32_t>(busy_until - ends) >= 0) {
        return;
    }
    busy       = true;
    busy_until = ends;
    haptics::buzz(length);
}

void update(std::uint32_t now)
{
    if (busy && static_cast<std::int32_t>(now - busy_until) >= 0) {
        busy = false;
    }
}

// The motor stops by itself.
void stop()
{
    busy = false;
}

}  // namespace duo::feel
