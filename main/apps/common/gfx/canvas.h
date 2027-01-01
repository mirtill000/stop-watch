/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "dark_colors.h"
#include "density.h"
#include "smooth_shapes.h"

#include <cstdio>
#include <M5GFX.h>
#include <lvgl.h>
#include <array>
#include <cstdint>
#include <memory>
#include <utility>

namespace gfx {

// Where the apps draw, with the same functions and coordinates of the library. When it is dense each shape, text and
// icon is made with the pixels of the panel: otherwise it is made with fewer of them and enlarged later. A function of
// the library that is not here does not know about it: add it before using it on a dense canvas.
class Canvas : public lgfx::LGFX_Sprite {
    using Base = lgfx::LGFX_Sprite;

public:
    using Base::Base;

    // Before its memory is given. The shift stays.
    void setDense(bool dense)
    {
        _dense = dense;
        Base::setMargin(dense ? static_cast<std::uint16_t>((round_screen::PanelSize - round_screen::PictureSize) / 2)
                              : static_cast<std::uint16_t>(round_screen::CanvasMargin));
    }
    bool isDense() const
    {
        return _dense;
    }
    // For the memory of a dense one or not, that shows the whole glass.
    static int sideOf(bool dense)
    {
        return dense ? round_screen::PictureSize : round_screen::CanvasSize;
    }
    // Pixels for each coordinate.
    float scale() const
    {
        return _dense ? density::real(1.0F) : 1.0F;
    }
    // The next picture goes some pixels away, so that the same ones are not always on. Only when dense. It begins with
    // fillScreen(): what is drawn over a picture stays in its place.
    void setShift(int x, int y)
    {
        _next_shift = {x, y};
    }

    // The colors that follow were made for a light background: that one becomes black, and the others go with it. It
    // is the last one that filled the canvas. Not the pictures.
    void setOnBlack(bool on_black)
    {
        _on_black = on_black;
        _ground   = 0;
        _known    = {};
    }
    bool isOnBlack() const
    {
        return _on_black;
    }
    template <typename Color>
    std::uint32_t tint(const Color& color)
    {
        return tintRgb(lgfx::convert_to_rgb888(color));
    }
    template <typename Color>
    void fillScreen(const Color& color)
    {
        setGround(lgfx::convert_to_rgb888(color));
        beginPicture();
        fillAll(tint(color));
    }
    // As fillScreen(), for a game that then covers every pixel by itself: nothing is written here.
    template <typename Color>
    void beginScreen(const Color& color)
    {
        setGround(lgfx::convert_to_rgb888(color));
        beginPicture();
    }
    template <typename Color>
    void clear(const Color& color)
    {
        fillScreen(color);
        setBaseColor(color);
    }
    template <typename Color>
    void setTextColor(const Color& color)
    {
        _text = tint(color);
        Base::setTextColor(_text);
    }
    template <typename Color>
    void setBaseColor(const Color& color)
    {
        _behind = tint(color);
        Base::setBaseColor(_behind);
    }

    // As its memory is.
    int pixelMargin() const
    {
        return static_cast<int>(Base::margin());
    }
    int pixelWidth()
    {
        return static_cast<int>(Base::width());
    }
    int pixelHeight()
    {
        return static_cast<int>(Base::height());
    }
    // A coordinate, as a pixel of the memory.
    float pixelX(float x) const
    {
        return _dense ? density::real(x) + static_cast<float>(_shift.x) : x;
    }
    float pixelY(float y) const
    {
        return _dense ? density::real(y) + static_cast<float>(_shift.y) : y;
    }
    // The functions of the library, with the pixels.
    Base& pixels()
    {
        return *this;
    }

    std::int32_t width() const
    {
        return _dense ? round_screen::CanvasSize : Base::width();
    }
    std::int32_t height() const
    {
        return _dense ? round_screen::CanvasSize : Base::height();
    }
    std::uint16_t margin() const
    {
        return _dense ? static_cast<std::uint16_t>(round_screen::CanvasMargin) : Base::margin();
    }

    void setFont(const lgfx::IFont* font)
    {
        Base::setFont(fontOf(font, _dense));
    }
    std::int32_t fontHeight(const lgfx::IFont* font)
    {
        return _dense ? density::measured(Base::fontHeight(fontOf(font, true))) : Base::fontHeight(font);
    }
    std::int32_t textWidth(const char* text)
    {
        return _dense ? density::measured(Base::textWidth(text)) : Base::textWidth(text);
    }
    std::int32_t textWidth(const char* text, const lgfx::IFont* font)
    {
        return _dense ? density::measured(Base::textWidth(text, fontOf(font, true))) : Base::textWidth(text, font);
    }
    std::size_t drawString(const char* text, int x, int y)
    {
        if (_on_black && _ground != 0) {
            Base::setTextColor(dark_colors::readable(_text, _behind));
        }
        return _dense ? Base::drawString(text, edgeX(x), edgeY(y)) : Base::drawString(text, x, y);
    }

    void setClipRect(int x, int y, int width, int height)
    {
        _clip = {x, y, width, height};
        if (_dense) {
            const auto to = place(x, y, width, height);
            Base::setClipRect(to.x, to.y, to.width, to.height);
        } else {
            Base::setClipRect(x, y, width, height);
        }
    }
    void clearClipRect()
    {
        _clip = {};
        Base::clearClipRect();
    }
    void getClipRect(std::int32_t* x, std::int32_t* y, std::int32_t* width, std::int32_t* height);

    template <typename Color>
    void fillRect(int x, int y, int width, int height, const Color& color)
    {
        if (_dense) {
            const auto to = place(x, y, width, height);
            smooth::fillRect(*this, to.x, to.y, to.width, to.height, tint(color));
        } else {
            smooth::fillRect(*this, x, y, width, height, tint(color));
        }
    }
    template <typename Color>
    void fillRectAlpha(int x, int y, int width, int height, std::uint8_t alpha, const Color& color)
    {
        if (_dense) {
            const auto to = place(x, y, width, height);
            smooth::fillRectAlpha(*this, to.x, to.y, to.width, to.height, alpha, tint(color));
        } else {
            smooth::fillRectAlpha(*this, x, y, width, height, alpha, tint(color));
        }
    }
    template <typename Color>
    void drawFastHLine(int x, int y, int width, const Color& color)
    {
        fillRect(x, y, width, 1, color);
    }
    template <typename Color>
    void drawFastVLine(int x, int y, int height, const Color& color)
    {
        fillRect(x, y, 1, height, color);
    }
    template <typename Color>
    void drawPixel(int x, int y, const Color& color)
    {
        if (_dense) {
            fillRect(x, y, 1, 1, color);
        } else {
            Base::drawPixel(x, y, tint(color));
        }
    }
    template <typename Color>
    void fillRoundRect(int x, int y, int width, int height, int radius, const Color& color)
    {
        if (_dense) {
            const auto to = place(x, y, width, height);
            Base::fillRoundRect(to.x, to.y, to.width, to.height, density::edge(radius), tint(color));
        } else {
            Base::fillRoundRect(x, y, width, height, radius, tint(color));
        }
    }
    template <typename Color>
    void drawRoundRect(int x, int y, int width, int height, int radius, const Color& color)
    {
        if (_dense) {
            const auto to = place(x, y, width, height);
            Base::drawRoundRect(to.x, to.y, to.width, to.height, density::edge(radius), tint(color));
        } else {
            Base::drawRoundRect(x, y, width, height, radius, tint(color));
        }
    }
    template <typename Color>
    void fillSmoothRoundRect(int x, int y, int width, int height, int radius, const Color& color)
    {
        if (_dense) {
            const auto to = place(x, y, width, height);
            smooth::fillRoundRect(*this, to.x, to.y, to.width, to.height, density::edge(radius), tint(color));
        } else {
            smooth::fillRoundRect(*this, x, y, width, height, radius, tint(color));
        }
    }
    template <typename Color>
    void fillSmoothCircle(int x, int y, int radius, const Color& color)
    {
        if (_dense) {
            // Always as wide as it is high.
            const int size = density::edge(2 * radius + 1);
            smooth::fillRoundRect(*this, edgeX(x - radius), edgeY(y - radius), size, size, size / 2, tint(color));
        } else {
            smooth::fillRoundRect(*this, x - radius, y - radius, 2 * radius + 1, 2 * radius + 1, radius, tint(color));
        }
    }
    // A circle that is not on a whole coordinate: what moves slowly does not jump from a pixel to the next one. The
    // middle of the glass is 120, 120.
    template <typename Color>
    void fillDot(float x, float y, float radius, const Color& color)
    {
        const float across = pixelX(x) - 0.5F;
        const float down   = pixelY(y) - 0.5F;
        smooth::drawWedge(*this, across, down, across, down, radius * scale(), radius * scale(), tint(color));
    }
    template <typename Color>
    void fillCircle(int x, int y, int radius, const Color& color)
    {
        if (_dense) {
            Base::fillCircle(centerX(x), centerY(y), density::length(radius), tint(color));
        } else {
            Base::fillCircle(x, y, radius, tint(color));
        }
    }
    template <typename Color>
    void drawCircle(int x, int y, int radius, const Color& color)
    {
        fillArc(x, y, radius, radius, 0.0F, 360.0F, color);
    }
    template <typename Color>
    void fillEllipse(int x, int y, int radiusX, int radiusY, const Color& color)
    {
        if (_dense) {
            Base::fillEllipse(centerX(x), centerY(y), density::length(radiusX), density::length(radiusY), tint(color));
        } else {
            Base::fillEllipse(x, y, radiusX, radiusY, tint(color));
        }
    }
    template <typename Color>
    void drawEllipse(int x, int y, int radiusX, int radiusY, const Color& color)
    {
        if (_dense) {
            Base::drawEllipse(centerX(x), centerY(y), density::length(radiusX), density::length(radiusY), tint(color));
        } else {
            Base::drawEllipse(x, y, radiusX, radiusY, tint(color));
        }
    }
    template <typename Color>
    void fillTriangle(int x0, int y0, int x1, int y1, int x2, int y2, const Color& color)
    {
        if (_dense) {
            smooth::fillTriangle(*this, centerX(x0), centerY(y0), centerX(x1), centerY(y1), centerX(x2), centerY(y2),
                                 tint(color));
        } else {
            smooth::fillTriangle(*this, x0, y0, x1, y1, x2, y2, tint(color));
        }
    }
    template <typename Color>
    void fillArc(int x, int y, int outer, int inner, float start, float end, const Color& color)
    {
        if (outer < inner) {
            std::swap(outer, inner);
        }
        // The edges of the pixels of both radii. Without a hole there is no edge inside.
        const float hole = inner > 0 ? (static_cast<float>(inner) - 0.5F) * scale() : -1.0F;
        smooth::fillArc(*this, pixelX(static_cast<float>(x) + 0.5F) - 0.5F, pixelY(static_cast<float>(y) + 0.5F) - 0.5F,
                        (static_cast<float>(outer) + 0.5F) * scale(), hole, start, end, tint(color));
    }
    template <typename Color>
    void drawLine(int x0, int y0, int x1, int y1, const Color& color)
    {
        if (_dense) {
            Base::drawLine(centerX(x0), centerY(y0), centerX(x1), centerY(y1), tint(color));
        } else {
            Base::drawLine(x0, y0, x1, y1, tint(color));
        }
    }
    template <typename Color>
    void drawWideLine(int x0, int y0, int x1, int y1, float radius, const Color& color)
    {
        drawWedgeLine(x0, y0, x1, y1, radius, radius, color);
    }
    template <typename Color>
    void drawWedgeLine(int x0, int y0, int x1, int y1, float start, float end, const Color& color)
    {
        if (_dense) {
            smooth::drawWedge(*this, static_cast<float>(centerX(x0)), static_cast<float>(centerY(y0)),
                              static_cast<float>(centerX(x1)), static_cast<float>(centerY(y1)), density::real(start),
                              density::real(end), tint(color));
        } else {
            smooth::drawWedge(*this, static_cast<float>(x0), static_cast<float>(y0), static_cast<float>(x1),
                              static_cast<float>(y1), start, end, tint(color));
        }
    }
    // A picture made for the other density has larger pixels.
    template <typename Pixel>
    void pushImage(int x, int y, int width, int height, const Pixel* data)
    {
        if (!_dense) {
            Base::pushImage(x, y, width, height, data);
            return;
        }
        for (int row = 0; row < height; ++row) {
            for (int column = 0; column < width;) {
                const auto color = data[row * width + column];
                int end          = column + 1;
                while (end < width && data[row * width + end].raw == color.raw) {
                    ++end;
                }
                fillRect(x + column, y + row, end - column, 1, lgfx::color888(color.R8(), color.G8(), color.B8()));
                column = end;
            }
        }
    }
    void qrcode(const char* text, int x, int y, int width, std::uint8_t version);
    // A picture with only its opacity, as those of the status bar, over what is there.
    void drawMask(const lv_image_dsc_t* mask, int x, int y, std::uint32_t color, std::uint8_t opacity = 255);

    // Another one with the same size and density, for the whole glass, in the large memory. Nothing without room.
    static std::unique_ptr<Canvas> make(bool dense, lgfx::color_depth_t depth);
    static std::unique_ptr<Canvas> like(Canvas& other);
    static std::unique_ptr<Canvas> copyOf(Canvas& other);
    // Whether what was drawn on one can be copied to the other and lands in the same place.
    bool isLike(const Canvas& other) const
    {
        return _dense == other._dense && _shift.x == other._shift.x && _shift.y == other._shift.y;
    }
    // A small picture of its own, without what is around it, with these coordinates and the density of another one.
    static std::unique_ptr<Canvas> sprite(const Canvas& other, int width, int height);
    // Everything that is drawn there. False when they are not alike: one of the two changed density.
    bool copy(Canvas& from);
    // Only what the round glass shows, a fifth less: for a picture that stays in its place.
    bool copySeen(Canvas& from);

    // The same font, drawn quickly, and made for the pixels of the panel if it is sharp.
    static const lgfx::IFont* fontOf(const lgfx::IFont* font, bool sharp);

private:
    void fillAll(std::uint32_t color)
    {
        constexpr int All = 2 * round_screen::PanelSize;
        smooth::fillRect(*this, -pixelMargin(), -pixelMargin(), All, All, color);
    }
    void beginPicture()
    {
        std::int32_t x      = 0;
        std::int32_t y      = 0;
        std::int32_t across = 0;
        std::int32_t down   = 0;
        Base::getClipRect(&x, &y, &across, &down);
        if (across == Base::width() && down == Base::height()) {
            _shift = _next_shift;
        }
    }
    friend class TrueColors;

    struct Shift {
        int x = 0;
        int y = 0;
    };

    struct Known {
        std::uint32_t color = 0;
        std::uint32_t shown = 0;
    };

    void setGround(std::uint32_t color);
    std::uint32_t tintRgb(std::uint32_t color)
    {
        return _on_black && _ground != 0 ? turned(color) : color;
    }
    std::uint32_t turned(std::uint32_t color);
    const lv_image_dsc_t* startMask(const lv_image_dsc_t* mask, int& x, int& y);
    int edgeX(int x) const
    {
        return density::edge(x) + _shift.x;
    }
    int edgeY(int y) const
    {
        return density::edge(y) + _shift.y;
    }
    int centerX(int x) const
    {
        return density::center(x) + _shift.x;
    }
    int centerY(int y) const
    {
        return density::center(y) + _shift.y;
    }
    density::Rectangle place(int x, int y, int width, int height) const
    {
        auto result = density::rectangle(x, y, width, height);
        result.x += _shift.x;
        result.y += _shift.y;
        return result;
    }

    bool _dense    = false;
    bool _on_black = false;
    // Without a light one there is nothing to change.
    std::uint32_t _ground = 0;
    std::uint32_t _text   = 0;
    std::uint32_t _behind = 0;
    // The last colors: they are few, and used again at each picture.
    std::array<Known, 8> _known{};
    Shift _shift;
    Shift _next_shift;
    density::Rectangle _clip;
};

// While it lives the colors are drawn as they are: for pictures, and for what is read by a camera.
class TrueColors {
public:
    explicit TrueColors(Canvas& canvas) : _canvas(canvas), _kept(canvas._on_black)
    {
        _canvas._on_black = false;
    }
    ~TrueColors()
    {
        _canvas._on_black = _kept;
    }
    TrueColors(const TrueColors&)            = delete;
    TrueColors& operator=(const TrueColors&) = delete;

private:
    Canvas& _canvas;
    const bool _kept;
};

// For what draws the letters by itself on the pixels of a dense canvas.
const lv_font_t* sharpFont(const lv_font_t* font);

}  // namespace gfx
