/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "canvas_font.h"

#include "canvas_pixels.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/gfx/canvas.h>
#include <array>
#include <cstddef>
#include <lvgl.h>

namespace {

// Of four bits: from nothing to everything.
constexpr int Levels = 16;
constexpr int Most   = Levels - 1;

struct Rgb {
    explicit Rgb(std::uint32_t color)
        : red(static_cast<int>(color >> 16U & 0xFFU)),
          green(static_cast<int>(color >> 8U & 0xFFU)),
          blue(static_cast<int>(color & 0xFFU))
    {
    }

    int red;
    int green;
    int blue;
};

struct Letter {
    const std::uint8_t* bits;
    // In half bytes, from a row to the next one.
    int stride;
    int left;
    int top;
    int width;
    int height;

    int level(int place) const
    {
        const auto pair = bits[place >> 1];
        return (place & 1) != 0 ? pair & 0x0F : pair >> 4;
    }
};

template <typename Pixel>
void drawLetter(gfx::Canvas& canvas, const Letter& letter, std::uint32_t color, bool on_picture)
{
    const gfx::CanvasPixels<Pixel> pixels(canvas);
    std::int32_t x      = 0;
    std::int32_t y      = 0;
    std::int32_t width  = 0;
    std::int32_t height = 0;
    canvas.pixels().getClipRect(&x, &y, &width, &height);
    const int first = std::max<int>({pixels.first, x, letter.left});
    const int last  = std::min<int>({pixels.last_x, x + width - 1, letter.left + letter.width - 1});
    const int top   = std::max<int>({pixels.first, y, letter.top});
    const int end   = std::min<int>({pixels.last_y, y + height - 1, letter.top + letter.height - 1});
    const Rgb over(color);
    const Pixel full(static_cast<std::uint8_t>(over.red), static_cast<std::uint8_t>(over.green),
                     static_cast<std::uint8_t>(over.blue));
    std::array<Pixel, Levels> shades;
    if (!on_picture) {
        const Rgb under(canvas.pixels().getBaseColor());
        for (int level = 0; level < Levels; ++level) {
            const auto mix = [level](int from, int to) {
                return static_cast<std::uint8_t>(from + ((to - from) * level + Most / 2) / Most);
            };
            shades[static_cast<std::size_t>(level)] =
                Pixel(mix(under.red, over.red), mix(under.green, over.green), mix(under.blue, over.blue));
        }
    }
    for (int row = top; row <= end; ++row) {
        auto* const line = pixels.row(row);
        int place        = (row - letter.top) * letter.stride + first - letter.left;
        for (int column = first; column <= last; ++column, ++place) {
            const int level = letter.level(place);
            if (level == 0) {
                continue;
            }
            if (level == Most) {
                line[column] = full;
            } else if (!on_picture) {
                line[column] = shades[static_cast<std::size_t>(level)];
            } else {
                auto& pixel    = line[column];
                const int part = (level * 256 + Most / 2) / Most;
                const auto mix = [part](int from, int to) {
                    return static_cast<std::uint8_t>((to * part + from * (256 - part) + 128) >> 8);
                };
                pixel.set(mix(pixel.R8(), over.red), mix(pixel.G8(), over.green), mix(pixel.B8(), over.blue));
            }
        }
    }
}

}  // namespace

namespace gfx {

std::size_t CanvasFont::drawChar(lgfx::LGFXBase* gfx, std::int32_t x, std::int32_t y, std::uint16_t code,
                                 const lgfx::TextStyle* style, lgfx::FontMetrics* metrics, std::int32_t& filled_x) const
{
    const auto library = [&] { return LVGLFont::drawChar(gfx, x, y, code, style, metrics, filled_x); };
    lv_font_glyph_dsc_t glyph{};
    // A text with its own background is left to the library.
    if (getFont() == nullptr || style->back_rgb888 != style->fore_rgb888 || style->size_x != 1.0F || style->size_y != 1.0F ||
        !lv_font_get_glyph_dsc(getFont(), &glyph, code, 0)) {
        return library();
    }
    if (glyph.format != LV_FONT_GLYPH_FORMAT_A4) {
        lv_font_glyph_release_draw_data(&glyph);
        return library();
    }
    if (glyph.box_w != 0 && glyph.box_h != 0) {
        const auto* bits = static_cast<const std::uint8_t*>(lv_font_get_glyph_static_bitmap(&glyph));
        auto& canvas     = *static_cast<Canvas*>(gfx);
        if (bits == nullptr || canvas.getBuffer() == nullptr) {
            lv_font_glyph_release_draw_data(&glyph);
            return library();
        }
        const int under = metrics->baseline - (glyph.ofs_y + glyph.box_h);
        const Letter letter{bits,
                            glyph.stride != 0 ? glyph.stride * 2 : glyph.box_w,
                            static_cast<int>(x + glyph.ofs_x),
                            static_cast<int>(y + metrics->y_offset + under),
                            glyph.box_w,
                            glyph.box_h};
        // The display of the device swaps the bytes, the simulator does not.
        if ((canvas.getColorDepth() & lgfx::color_depth_t::nonswapped) != 0) {
            drawLetter<lgfx::rgb565_t>(canvas, letter, style->fore_rgb888, _on_picture);
        } else {
            drawLetter<lgfx::swap565_t>(canvas, letter, style->fore_rgb888, _on_picture);
        }
    }
    const auto advance = static_cast<std::size_t>(metrics->x_advance);
    lv_font_glyph_release_draw_data(&glyph);
    return advance;
}

}  // namespace gfx
