/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// The motor, for what must be noticed also without a sound.
namespace haptics {

// The two lengths of the games: something felt under the hand, and something that went wrong or cannot wait.
constexpr std::uint32_t Touch = 40;
constexpr std::uint32_t Blow  = 180;

bool enabled();
bool setEnabled(bool enabled);
// Does nothing when it is turned off in Settings.
void buzz(std::uint32_t ms);

}  // namespace haptics
