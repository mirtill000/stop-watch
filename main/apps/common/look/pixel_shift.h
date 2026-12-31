/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// Moves the whole picture by a pixel each minute, around a small square, so that the fixed parts of a screen do not
// always light the same pixels: on this panel those would fade before the others. No dependency on the hardware.
namespace pixel_shift {

// In pixels of the panel, from the place of the picture.
inline constexpr int Reach = 3;
inline constexpr int Side  = 2 * Reach;
// Minutes, until it begins again.
inline constexpr int Steps = 4 * Side;

struct Shift {
    int x = 0;
    int y = 0;
};

constexpr Shift at(std::uint32_t minute)
{
    const int step  = static_cast<int>(minute % static_cast<std::uint32_t>(Steps));
    const int along = step % Side;
    switch (step / Side) {
        case 0:
            return {along - Reach, -Reach};
        case 1:
            return {Reach, along - Reach};
        case 2:
            return {Reach - along, Reach};
        default:
            return {-Reach, Reach - along};
    }
}

}  // namespace pixel_shift
