/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "canvas.h"

#include <M5GFX.h>
#include <array>
#include <assets/assets.h>
#include <cstring>

namespace gfx {

namespace {

// On what is already drawn: many texts are over a picture, or change color with the theme.
constexpr auto Blend = lgfx::lvgl_font_blend_t::destination;

struct FontPair {
    const lv_font_t* font;
    const lv_font_t* sharp;
    lgfx::LVGLFont drawn;
};

const FontPair* findPair(const lv_font_t* font)
{
    static const std::array<FontPair, 11> pairs = {{
        {&font_noto_sans_semibold_14, &font_noto_sans_semibold_14_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_14_sharp, Blend}},
        {&font_noto_sans_semibold_16, &font_noto_sans_semibold_16_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_16_sharp, Blend}},
        {&font_noto_sans_semibold_18, &font_noto_sans_semibold_18_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_18_sharp, Blend}},
        {&font_noto_sans_semibold_20, &font_noto_sans_semibold_20_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_20_sharp, Blend}},
        {&font_noto_sans_semibold_24, &font_noto_sans_semibold_24_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_24_sharp, Blend}},
        {&font_noto_sans_semibold_32, &font_noto_sans_semibold_32_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_32_sharp, Blend}},
        {&font_noto_sans_semibold_64, &font_noto_sans_semibold_64_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_64_sharp, Blend}},
        {&font_noto_sans_medium_24, &font_noto_sans_medium_24_sharp,
         lgfx::LVGLFont{&font_noto_sans_medium_24_sharp, Blend}},
        {&font_noto_sans_semibold_116, &font_noto_sans_semibold_116_sharp,
         lgfx::LVGLFont{&font_noto_sans_semibold_116_sharp, Blend}},
        {&font_noto_sans_extra_light_88, &font_noto_sans_extra_light_88_sharp,
         lgfx::LVGLFont{&font_noto_sans_extra_light_88_sharp, Blend}},
        {&font_noto_sans_bold_14, &font_noto_sans_bold_14_sharp, lgfx::LVGLFont{&font_noto_sans_bold_14_sharp, Blend}},
    }};
    for (const auto& pair : pairs) {
        if (pair.font == font) {
            return &pair;
        }
    }
    return nullptr;
}

const lv_image_dsc_t* sharpMask(const lv_image_dsc_t* mask)
{
    struct Pair {
        const lv_image_dsc_t* mask;
        const lv_image_dsc_t* sharp;
    };
    static constexpr std::array<Pair, 5> Pairs = {{
        {&image_status_battery_outline, &image_status_battery_outline_sharp},
        {&image_status_battery_lightning, &image_status_battery_lightning_sharp},
        {&image_status_no_sound, &image_status_no_sound_sharp},
        {&image_status_volume_down, &image_status_volume_down_sharp},
        {&image_status_volume_up, &image_status_volume_up_sharp},
    }};
    for (const auto& pair : Pairs) {
        if (pair.mask == mask) {
            return pair.sharp;
        }
    }
    return nullptr;
}

}  // namespace

const lv_font_t* sharpFont(const lv_font_t* font)
{
    const auto* pair = findPair(font);
    return pair != nullptr ? pair->sharp : font;
}

const lgfx::IFont* Canvas::sharpFont(const lgfx::IFont* font)
{
    if (font == nullptr || font->getType() != lgfx::IFont::font_type_t::ft_lvgl) {
        return font;
    }
    const auto* pair = findPair(static_cast<const lgfx::LVGLFont*>(font)->getFont());
    return pair != nullptr ? &pair->drawn : font;
}

void Canvas::setGround(std::uint32_t color)
{
    const std::uint32_t ground = _on_black && dark_colors::isLight(color) ? color : 0U;
    if (ground != _ground) {
        _ground = ground;
        _known  = {};
    }
}

std::uint32_t Canvas::turned(std::uint32_t color)
{
    // Black, that is never pure in the apps, is the empty place.
    auto& known = _known[(color ^ color >> 9U ^ color >> 17U) % _known.size()];
    if (known.color != color || color == 0U) {
        known = {color, dark_colors::onBlack(color, _ground)};
    }
    return known.shown;
}

void Canvas::getClipRect(std::int32_t* x, std::int32_t* y, std::int32_t* width, std::int32_t* height)
{
    if (!_dense) {
        Base::getClipRect(x, y, width, height);
        return;
    }
    // Without one it is the whole glass.
    constexpr int First = -round_screen::CanvasMargin;
    const bool all      = _clip.width <= 0;
    *x                  = all ? First : _clip.x;
    *y                  = all ? First : _clip.y;
    *width              = all ? round_screen::BufferSize : _clip.width;
    *height             = all ? round_screen::BufferSize : _clip.height;
}

void Canvas::qrcode(const char* text, int x, int y, int width, std::uint8_t version)
{
    if (!_dense) {
        Base::qrcode(text, x, y, width, version);
        return;
    }
    // Its squares are as large as whole pixels: it fills the same place with larger ones, when they fit.
    const auto to = place(x, y, width, width);
    Base::qrcode(text, to.x, to.y, to.width, version);
}

const lv_image_dsc_t* Canvas::startMask(const lv_image_dsc_t* mask, int& x, int& y)
{
    if (!_dense) {
        return mask;
    }
    const auto* sharp = sharpMask(mask);
    x                 = edgeX(x);
    y                 = edgeY(y);
    return sharp != nullptr ? sharp : mask;
}

void Canvas::drawMask(const lv_image_dsc_t* mask, int x, int y, std::uint32_t color, std::uint8_t opacity)
{
    if (mask == nullptr || mask->header.cf != LV_COLOR_FORMAT_A8 || mask->data == nullptr || opacity == 0U) {
        return;
    }
    color            = tintRgb(color);
    mask             = startMask(mask, x, y);
    const int width  = static_cast<int>(mask->header.w);
    const int height = static_cast<int>(mask->header.h);
    const int stride = static_cast<int>(mask->header.stride);
    if (width <= 0 || height <= 0 || stride < width) {
        return;
    }
    const auto* pixels = static_cast<const std::uint8_t*>(mask->data);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width;) {
            const std::uint8_t cover = pixels[row * stride + column];
            const int start          = column;
            while (column < width && pixels[row * stride + column] == cover) {
                ++column;
            }
            const auto alpha = opacity == 255U ? cover : static_cast<std::uint8_t>((cover * opacity + 127U) / 255U);
            if (alpha == 255U) {
                Base::fillRect(x + start, y + row, column - start, 1, color);
            } else if (alpha != 0U) {
                Base::fillRectAlpha(x + start, y + row, column - start, 1, alpha, color);
            }
        }
    }
}

std::unique_ptr<Canvas> Canvas::make(bool dense, lgfx::color_depth_t depth)
{
    auto canvas = std::make_unique<Canvas>();
    canvas->setColorDepth(depth);
    canvas->setPsram(true);
    canvas->setDense(dense);
    if (canvas->createSprite(sideOf(dense), sideOf(dense)) == nullptr) {
        return nullptr;
    }
    return canvas;
}

std::unique_ptr<Canvas> Canvas::like(Canvas& other)
{
    auto canvas = make(other.isDense(), other.getColorDepth());
    if (canvas != nullptr) {
        canvas->_shift      = other._shift;
        canvas->_next_shift = other._shift;
    }
    return canvas;
}

std::unique_ptr<Canvas> Canvas::sprite(const Canvas& other, int width, int height)
{
    auto canvas = std::make_unique<Canvas>();
    canvas->setColorDepth(other.getColorDepth());
    canvas->setPsram(true);
    canvas->_dense = other._dense;
    canvas->setMargin(0);
    const int across = other._dense ? density::edge(width) : width;
    const int down   = other._dense ? density::edge(height) : height;
    return canvas->createSprite(across, down) == nullptr ? nullptr : std::move(canvas);
}

std::unique_ptr<Canvas> Canvas::copyOf(Canvas& other)
{
    auto canvas = like(other);
    if (canvas != nullptr) {
        canvas->copy(other);
    }
    return canvas;
}

bool Canvas::copy(Canvas& from)
{
    if (from.isDense() != _dense || from.bufferLength() != bufferLength()) {
        return false;
    }
    std::memcpy(getBuffer(), from.getBuffer(), from.bufferLength());
    return true;
}

}  // namespace gfx
