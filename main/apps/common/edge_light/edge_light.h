/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// A ring of light on the edge of the glass, in place of the color LED that this device does not have. It is over any
// picture: the volume, the charge, a timer that runs, what rings, the end of a game.
namespace edge_light {

// Lights up and goes out.
void flash(std::uint32_t color, std::uint32_t milliseconds = 1200);

// Called by the main loop.
void update(std::uint32_t now);

}  // namespace edge_light
