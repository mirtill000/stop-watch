/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// The time in the dark: when the display would turn off, thin digits stay on it with the lowest light. They change and
// move once a minute. The program sees a display that is off, so nothing else changes.
namespace ambient {

enum class Mode : std::uint8_t {
    Off,
    // While the battery is not used.
    Charging,
    Always,
    Count,
};
inline constexpr const char* Names[] = {"Off", "On charge", "Always"};

Mode mode();
bool setMode(Mode mode);

// Called by the main loop, after the display.
void update(std::uint32_t now);

}  // namespace ambient
