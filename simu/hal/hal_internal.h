/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

namespace hal::internal {

// The mouse as a finger.
bool touchRead(int& x, int& y);

}  // namespace hal::internal
