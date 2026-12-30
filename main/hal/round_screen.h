/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// The canvas of the apps on the round display of the StopWatch. The square of 240x240 with the texts and the controls
// is the largest one that fits in the circle, so nothing is cut. Around it the canvas goes on up to the glass, with
// coordinates below zero and beyond 240, for the pictures. No dependency on the hardware.
namespace round_screen {

inline constexpr int PanelSize  = 466;
inline constexpr int CanvasSize = 240;
// As the square of the canvas is seen on the panel.
inline constexpr int PictureSize  = 330;
inline constexpr int CanvasMargin = 50;
// The side of the buffer of the canvas.
inline constexpr int BufferSize           = CanvasSize + 2 * CanvasMargin;
inline constexpr std::size_t BufferPixels = static_cast<std::size_t>(BufferSize) * BufferSize;
// The panel only takes even positions and sizes.
inline constexpr int StripRows           = 10;
inline constexpr int StripCount          = (PanelSize + StripRows - 1) / StripRows;
inline constexpr std::size_t StripPixels = static_cast<std::size_t>(PanelSize) * StripRows;

static_assert(BufferSize * PictureSize >= PanelSize * CanvasSize && StripRows % 2 == 0 && PanelSize % 2 == 0);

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
// The same place in the coordinates of the canvas, and back.
Point toCanvas(Point picture);
Point fromCanvas(Point canvas);

// What is already on the panel, as a number for each small part of it: only the parts that changed are sent again. Two
// renderers may share it, each with its own strips.
class Shown {
public:
    // As wide as this many pixels of the canvas.
    static constexpr int BlockPixels = 20;
    static constexpr int Blocks      = BufferSize / BlockPixels;
    using Row                        = std::array<std::uint32_t, Blocks>;

    // The panel lost its picture.
    void forget()
    {
        for (auto& row : _rows) {
            row.fill(0);
        }
    }
    Row& row(int strip)
    {
        return _rows[static_cast<std::size_t>(strip)];
    }

private:
    // Zero: nothing is known.
    std::array<Row, StripCount> _rows{};
};

class Renderer {
public:
    // Swapped: the two bytes of each pixel are exchanged, as the panel wants them. It is so for the canvas and for the
    // strips. Without what is shown everything is always sent.
    explicit Renderer(bool swapped, Shown* shown = nullptr);

    // The buffer of the canvas, that must not change until the last strip.
    void begin(const std::uint16_t* buffer, int rotation);
    // Fills the pixels, at most StripPixels, and tells where they go: only what changed inside the circle, and without
    // width when nothing did. In any order.
    Strip fill(int index, std::uint16_t* pixels);

private:
    // Rows of the canvas that are read together when it is turned: its memory is slow, and gives them side by side.
    static constexpr int BlockRows = 12;
    using WideLine                 = std::array<std::uint16_t, PanelSize>;

    struct Place {
        std::uint16_t index  = 0;
        std::uint16_t weight = 0;
    };

    const std::uint16_t* canvasRow(int row);
    // Leaves in the strip only the columns that changed.
    void skipShown(int index, Strip& strip);
    template <bool Swapped>
    void widen(int row, int first, int last, WideLine& wide);
    template <bool Swapped>
    void fillRows(const Strip& strip, std::uint16_t* pixels);

    const bool _swapped;
    Shown* const _shown;
    const std::uint16_t* _buffer = nullptr;
    int _rotation                = 0;
    std::array<Place, PanelSize> _places{};
    // The first pixel of the panel that comes from this one of the canvas, or from one after it.
    std::array<std::uint16_t, BufferSize + 1> _starts{};
    // The first pixel of each row that is inside the circle.
    std::array<std::uint16_t, PanelSize> _inside{};
    alignas(4) std::array<WideLine, 2> _wide{};
    alignas(4) std::array<std::uint16_t, static_cast<std::size_t>(BlockRows) * BufferSize> _block{};
    int _block_start = -1;
};

}  // namespace round_screen
