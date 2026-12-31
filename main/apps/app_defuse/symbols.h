/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "defuse_rules.h"

#include <cstdint>

namespace gfx {
class Canvas;
}

namespace defuse {

std::uint32_t colorOf(Color color);
// About as wide as its size, around its middle. The background is what is seen through its holes.
void drawSymbol(gfx::Canvas& canvas, Symbol symbol, float x, float y, float size, std::uint32_t color,
                std::uint32_t background);

}  // namespace defuse
