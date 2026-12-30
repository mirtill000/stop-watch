/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// Of the pictures: how many, and the time to enlarge them and send them to the panel.
struct SendingCost {
    std::uint32_t pictures     = 0;
    std::uint64_t microseconds = 0;

    // The average time of one, in microseconds, after the other cost.
    int since(const SendingCost& start) const
    {
        const auto count = pictures - start.pictures;
        return count == 0 ? 0 : static_cast<int>((microseconds - start.microseconds) / count);
    }
};
