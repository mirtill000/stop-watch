/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// Something that is noticed without looking at the picture: the motor here, the light on the Chain Captain.
namespace duo::feel {

// From 0 to 1.
void pulse(float strength);
// To be called at each turn of the loop.
void update(std::uint32_t now);
void stop();

}  // namespace duo::feel
