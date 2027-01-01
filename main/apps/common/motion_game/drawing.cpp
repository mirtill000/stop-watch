/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "drawing.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/canvas_pixels.h>
#include <cmath>
#include <hal/hal.h>
#include <utility>

namespace motion_game {

Point around(float degrees, float radius, int x, int y)
{
    constexpr float Radians = 3.14159265F / 180.0F;
    return {x + static_cast<int>(std::lround(std::sin(degrees * Radians) * radius)),
            y - static_cast<int>(std::lround(std::cos(degrees * Radians) * radius))};
}

std::unique_ptr<gfx::Canvas> createSprite(int width, int height, int margin)
{
    auto sprite = std::make_unique<gfx::Canvas>(&GetHAL().gfxCanvas());
    sprite->setColorDepth(GetHAL().gfxCanvas().getColorDepth());
    sprite->setPsram(true);
    sprite->setMargin(static_cast<std::uint16_t>(margin));
    if (sprite->createSprite(width, height) == nullptr) {
        return nullptr;
    }
    return sprite;
}

rotated_picture::Picture pictureOf(gfx::Canvas& sprite)
{
    const gfx::CanvasPixels<std::uint16_t> pixels(sprite);
    return {pixels.row(0), sprite.pixelWidth(), sprite.pixelHeight(),
            (sprite.getColorDepth() & lgfx::color_depth_t::nonswapped) == 0, -pixels.first};
}

gfx::Canvas* Layer::prepare(gfx::Canvas& canvas, bool& empty)
{
    const bool whole = _width == 0;
    if (_picture == nullptr || (whole ? !_picture->isLike(canvas) : _picture->isDense() != canvas.isDense())) {
        // First the old one goes away: there may not be room for two.
        _picture.reset();
        _picture = whole ? gfx::Canvas::like(canvas) : gfx::Canvas::sprite(canvas, _width, _height);
        empty    = true;
    }
    return _picture.get();
}

void Layer::turnOn(gfx::Canvas& canvas, float x, float y, float degrees)
{
    if (_picture != nullptr) {
        rotated_picture::draw(pictureOf(*_picture), pictureOf(canvas), canvas.pixelX(x), canvas.pixelY(y), degrees);
    }
}

void write(gfx::Canvas& canvas, const char* text, int x, int y, const lgfx::IFont& font, std::uint32_t color,
           std::uint32_t background, lgfx::textdatum_t datum)
{
    canvas.setFont(&font);
    canvas.setTextDatum(datum);
    canvas.setTextColor(color);
    canvas.setBaseColor(background);
    canvas.drawString(text, x, y);
}

void drawWatch(gfx::Canvas& canvas, float x, float y, float radius, float degrees, std::uint32_t outline,
               std::uint32_t body)
{
    // The yellow button and the blue one, that also show which way is up.
    for (const auto& [side, color] : {std::pair{-38.0F, 0xF5C451U}, std::pair{38.0F, 0x5B8DEFU}}) {
        const auto at = [&, turn = degrees + side](float away) {
            const float angle = (turn + away) * 0.01745329F;
            return std::pair{x + std::sin(angle) * radius * 1.02F, y - std::cos(angle) * radius * 1.02F};
        };
        const auto from = at(-9.0F);
        const auto to   = at(9.0F);
        canvas.drawWideLine(from.first, from.second, to.first, to.second, radius * 0.14F, outline);
        canvas.drawWideLine(from.first, from.second, to.first, to.second, radius * 0.08F, color);
    }
    canvas.fillDot(x, y, radius, outline);
    canvas.fillDot(x, y, radius - std::max(3.0F, radius * 0.1F), body);
}

void drawDevice(gfx::Canvas& canvas, int x, int y, float degrees, std::uint32_t outline, std::uint32_t body)
{
    drawWatch(canvas, static_cast<float>(x), static_cast<float>(y), 56.0F, degrees, outline, body);
}

}  // namespace motion_game
