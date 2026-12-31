/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <cstdint>
#include <string>

// What is shown while the device starts: a page of the menu, with a ship's wheel in the tile.
namespace splash {

// The wheel turns with the seconds and stops.
void draw(gfx::Canvas& canvas, float seconds, const std::string& version);

// The same picture with a text in the place of the version and a bar in the panel, from 0 to 100.
void drawProgress(gfx::Canvas& canvas, const char* text, int percent);

}  // namespace splash
