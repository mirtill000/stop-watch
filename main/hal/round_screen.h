/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// The square canvas of the apps on the round display of the StopWatch. The canvas is enlarged to the largest square
// that fits in the circle, so nothing is cut, and the colors of its background go on around it. No dependency on the
// hardware.
namespace round_screen {

inline constexpr int PanelSize   = 466;
inline constexpr int CanvasSize  = 240;
inline constexpr int PictureSize = 330;
inline constexpr int Margin      = (PanelSize - PictureSize) / 2;
// As much as is seen on the glass at the left and at the right of the canvas, for who draws there too.
inline constexpr int SideWidth = 50;
inline constexpr int WideSize  = CanvasSize + 2 * SideWidth;
// The panel only takes even positions and sizes.
inline constexpr int StripRows           = 10;
inline constexpr std::size_t StripPixels = static_cast<std::size_t>(PanelSize) * StripRows;

static_assert(Margin % 2 == 0 && PictureSize % StripRows == 0 && Margin % StripRows % 2 == 0);

// A part of the panel, as wide as its pixels.
struct Strip {
    int x      = 0;
    int y      = 0;
    int width  = 0;
    int height = 0;
};

struct Point {
    int x = 0;
    int y = 0;
};

// Where a point of the panel is for who looks at the picture turned by this rotation.
Point toPicture(Point panel, int rotation);

// The colors that go on outside an edge: those of the background, without what only touches it. RGB565.
void backgroundOf(const std::uint16_t* edge, std::uint16_t* colors);

class Renderer {
public:
    // Swapped: the two bytes of each pixel are exchanged, as the panel wants them. It is so for the canvas and for the
    // strips.
    explicit Renderer(bool swapped);

    // The canvas must not change until the last strip. What is around it is sent only when it changes.
    void begin(const std::uint16_t* canvas, int rotation);
    // The same with two more pictures at its sides, SideWidth wide and as tall as the canvas. Everything is sent.
    void beginWide(const std::uint16_t* canvas, const std::uint16_t* left, const std::uint16_t* right, int rotation);
    // Fills the pixels, at most StripPixels, and tells where they go. False when there is nothing more.
    bool next(std::uint16_t* pixels, Strip& strip);
    // The panel lost its content.
    void forget()
    {
        _known = false;
    }

private:
    enum Edge { Top, Right, Bottom, Left, EdgeCount };
    using CanvasLine  = std::array<std::uint16_t, CanvasSize>;
    using PictureLine = std::array<std::uint16_t, PictureSize>;
    using WideLine    = std::array<std::uint32_t, PanelSize>;

    std::uint16_t ordered(std::uint16_t color) const
    {
        return _swapped ? static_cast<std::uint16_t>(color << 8 | color >> 8) : color;
    }
    std::uint16_t wideColor(int x, int y) const;
    void widePanelRow(int row, std::uint16_t* pixels);
    void widenRow(int row, WideLine& wide) const;
    void readRow(int row, CanvasLine& line) const;
    void readColumn(int column, CanvasLine& line) const;
    void updateEdge(Edge edge, const CanvasLine& line);
    const WideLine& wideRow(int row);
    void pictureRow(int row, std::uint16_t* pixels);
    void bandRow(int panelRow, const PictureLine& colors, std::uint16_t* pixels) const;

    const bool _swapped;
    bool _known                  = false;
    const std::uint16_t* _canvas = nullptr;
    const std::uint16_t* _left   = nullptr;
    const std::uint16_t* _right  = nullptr;
    int _rotation                = 0;
    int _row                     = PanelSize;
    std::array<bool, EdgeCount> _changed{};
    std::array<CanvasLine, EdgeCount> _edges{};
    // As they go to the panel.
    std::array<PictureLine, EdgeCount> _bands{};
    // The first pixel of each row that is inside the circle.
    std::array<std::uint16_t, PanelSize> _inside{};

    struct Place {
        std::uint16_t index = 0;
        std::uint8_t weight = 0;
    };
    // On the whole panel, from the start of the left picture.
    static Place placeOf(int panel);
    std::array<Place, PictureSize> _places{};
    std::array<WideLine, 2> _wide{};
    std::array<int, 2> _wide_rows{-1, -1};
};

}  // namespace round_screen
