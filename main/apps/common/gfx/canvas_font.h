/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <M5GFX.h>
#include <cstddef>
#include <cstdint>
#include <lvgl.h>

namespace gfx {

// The same letters of the library, written straight into the memory of a Canvas: that one reads each row of a letter,
// changes it and writes it back, through three conversions, and texts were up to half of the time of a picture. Only for
// a Canvas.
class CanvasFont : public lgfx::LVGLFont {
public:
    // The edges of the letters mix with what is there, or with the base color of the canvas.
    constexpr CanvasFont(const lv_font_t* font, bool on_picture)
        : LVGLFont(font, on_picture ? lgfx::lvgl_font_blend_t::destination : lgfx::lvgl_font_blend_t::base_color),
          _on_picture(on_picture)
    {
    }

    std::size_t drawChar(lgfx::LGFXBase* gfx, std::int32_t x, std::int32_t y, std::uint16_t code,
                         const lgfx::TextStyle* style, lgfx::FontMetrics* metrics,
                         std::int32_t& filled_x) const override;

private:
    bool _on_picture;
};

}  // namespace gfx
