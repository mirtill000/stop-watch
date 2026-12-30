/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "haptics.h"

#include <hal/hal.h>
#include <optional>

namespace {

constexpr char SavedKey[] = "vibration";
std::optional<bool> current;

}  // namespace

namespace haptics {

bool enabled()
{
    if (!current) {
        current = GetHAL().loadAppText(SavedKey) != "off";
    }
    return *current;
}

bool setEnabled(bool enabled)
{
    if (!GetHAL().saveAppText(SavedKey, enabled ? "" : "off")) {
        return false;
    }
    current = enabled;
    return true;
}

void buzz(std::uint32_t ms)
{
    if (enabled()) {
        GetHAL().vibrate(ms);
    }
}

}  // namespace haptics
