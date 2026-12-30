/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"

#include <cstdlib>
#include <mooncake_log.h>

// CHAIN_CAPTAIN_SIMU_MOTOR_LOG=1 writes in the log what the motor would do.
bool Hal::vibrate(std::uint32_t ms)
{
    if (std::getenv("CHAIN_CAPTAIN_SIMU_MOTOR_LOG") != nullptr) {
        mclog::tagInfo("HAL", "motor {} ms", ms);
    }
    return ms > 0;
}
