/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/rotated_picture/rotated_picture.h>
#include <cstdint>
#include <memory>

// Small shapes shared by the motion games.
namespace motion_game {

struct Point {
    int x;
    int y;
};

// Degrees clockwise from the top.
Point around(float degrees, float radius, int x, int y);

// Like the canvas. Empty without memory.
std::unique_ptr<gfx::Canvas> createSprite(int width, int height, int margin = 0);
rotated_picture::Picture pictureOf(gfx::Canvas& sprite);

void write(gfx::Canvas& canvas, const char* text, int x, int y, const lgfx::IFont& font, std::uint32_t color,
           std::uint32_t background, lgfx::textdatum_t datum = lgfx::textdatum_t::middle_center);

// The device seen from the front, turned clockwise by some degrees, for the instructions. About 116 pixels wide.
void drawDevice(gfx::Canvas& canvas, int x, int y, float degrees, std::uint32_t outline, std::uint32_t body);

}  // namespace motion_game
