/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// The motor, for what must be noticed also without a sound.
namespace haptics {

bool enabled();
bool setEnabled(bool enabled);
// Does nothing when it is turned off in Settings.
void buzz(std::uint32_t ms);

}  // namespace haptics
