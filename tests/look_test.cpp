/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <apps/common/gfx/dark_colors.h>
#include <apps/common/gfx/density.h>
#include <apps/common/look/pixel_shift.h>
#include <array>
#include <cstdlib>

namespace {

constexpr std::array<std::uint32_t, 12> Backgrounds = {0xCBDEEE, 0xF4F4F5, 0xFFE3E8, 0xD8F0E0, 0xFFF1C9, 0xE2DCF7,
                                                       0xFFFFFF, 0xC9EFF2, 0xFFD9BF, 0xDCE8D0, 0xEBD7F0, 0xB9D3F5};

void testDarkColors()
{
    using namespace dark_colors;
    for (const auto background : Backgrounds) {
        CHECK(isLight(background));
        // What fills the screen is off, a white card is just seen, a dark text is light.
        CHECK(onBlack(background, background) == 0);
        const auto card = onBlack(0xFFFFFE, background);
        CHECK(brightness(card) < 0.05F && card != 0);
        CHECK(brightness(onBlack(0x22304A, background)) > 0.5F);
    }
    CHECK(!isLight(0x000000) && !isLight(0x26324A));
    // Every strong or dark color can be read on black, and keeps its hue.
    int checked = 0;
    for (int red = 0; red <= 255; red += 15) {
        for (int green = 0; green <= 255; green += 15) {
            for (int blue = 0; blue <= 255; blue += 15) {
                const auto color = static_cast<std::uint32_t>(red << 16 | green << 8 | blue);
                const auto parts = split(color);
                const auto dark  = onBlack(color, 0xCBDEEE);
                CHECK(dark <= 0xFFFFFFU);
                if (parts.lightness < 0.7F) {
                    ++checked;
                    CHECK(contrast(dark, 0) >= 4.5F);
                    const float hue = std::fabs(split(dark).hue - parts.hue);
                    CHECK(parts.chroma < 0.1F || std::min(hue, 6.0F - hue) < 0.25F);
                }
                CHECK(contrast(readable(color, dark), dark) >= 3.0F);
            }
        }
    }
    CHECK(checked > 1000);
    CHECK(join(split(0x3D9BFF).hue, split(0x3D9BFF).saturation, split(0x3D9BFF).lightness) == 0x3D9BFFU);
}

void testDensity()
{
    using namespace density;
    CHECK(edge(0) == 0 && edge(240) == 330 && edge(120) == 165 && edge(-8) == -11);
    for (int x = -60; x < 300; ++x) {
        CHECK(std::abs(real(static_cast<float>(x)) - static_cast<float>(edge(x))) <= 0.5F);
        CHECK(edge(x + 1) > edge(x));
        for (int size = 1; size < 20; ++size) {
            // Two rectangles that touch still do, and none disappears.
            const auto first  = rectangle(x, x, size, size);
            const auto second = rectangle(x + size, x, size, size);
            CHECK(first.width > 0);
            CHECK(x + size >= 290 || x + size <= -50 || first.x + first.width == second.x);
        }
    }
    CHECK(length(1) == 1 && length(0) == 0);
    // The whole glass, also when the picture is moved.
    constexpr int Margin = round_screen::CanvasMargin;
    const auto whole     = rectangle(-Margin, -Margin, 240 + 2 * Margin, 240 + 2 * Margin);
    CHECK(whole.x <= -68 - pixel_shift::Reach && whole.x + whole.width >= 398 + pixel_shift::Reach);
    for (int pixels = 1; pixels < 400; ++pixels) {
        CHECK(real(static_cast<float>(measured(pixels))) + 0.001F >= static_cast<float>(pixels));
    }
}

void testShift()
{
    using namespace pixel_shift;
    int sum_x = 0;
    int sum_y = 0;
    for (std::uint32_t minute = 0; minute < Steps; ++minute) {
        const auto here = at(minute);
        const auto next = at(minute + 1);
        // One pixel at a time, never far, and all around.
        CHECK(std::abs(here.x - next.x) + std::abs(here.y - next.y) == 1);
        CHECK(std::abs(here.x) <= Reach && std::abs(here.y) <= Reach);
        sum_x += here.x;
        sum_y += here.y;
    }
    CHECK(sum_x == 0 && sum_y == 0);
}

}  // namespace

int main()
{
    testDarkColors();
    testDensity();
    testShift();
    return finish();
}
