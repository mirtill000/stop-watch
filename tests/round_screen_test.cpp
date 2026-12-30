/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <algorithm>
#include <hal/round_screen.h>
#include <memory>
#include <random>
#include <vector>

namespace {

using namespace round_screen;
constexpr std::uint16_t Red    = 0xF800;
constexpr std::uint16_t Blue   = 0x001F;
constexpr std::uint16_t Green  = 0x07E0;
constexpr std::uint16_t Marker = 0x1234;

using Canvas = std::vector<std::uint16_t>;
using Panel  = std::vector<std::uint16_t>;

int send(Renderer& renderer, const Canvas& canvas, int rotation, Panel& panel)
{
    std::vector<std::uint16_t> pixels(StripPixels);
    Strip strip;
    int sent = 0;
    renderer.begin(canvas.data(), rotation);
    while (renderer.next(pixels.data(), strip)) {
        // What the panel wants.
        CHECK(strip.x % 2 == 0 && strip.y % 2 == 0 && strip.width % 2 == 0 && strip.height % 2 == 0);
        CHECK(strip.width > 0 && strip.height > 0 && strip.x >= 0 && strip.x + strip.width <= PanelSize);
        CHECK(strip.y >= 0 && strip.y + strip.height <= PanelSize);
        CHECK(static_cast<std::size_t>(strip.width) * strip.height <= StripPixels);
        for (int row = 0; row < strip.height; ++row) {
            for (int column = 0; column < strip.width; ++column) {
                panel[(strip.y + row) * PanelSize + strip.x + column] = pixels[row * strip.width + column];
            }
        }
        sent += strip.width * strip.height;
    }
    return sent;
}

std::uint16_t at(const Panel& panel, int x, int y)
{
    return panel[y * PanelSize + x];
}

void fill(Canvas& canvas, int x, int y, int width, int height, std::uint16_t color)
{
    for (int row = y; row < y + height; ++row) {
        std::fill_n(canvas.begin() + row * CanvasSize + x, width, color);
    }
}

bool inside(int x, int y)
{
    const int dx = 2 * x + 1 - PanelSize;
    const int dy = 2 * y + 1 - PanelSize;
    return dx * dx + dy * dy <= PanelSize * PanelSize;
}

void testWhole()
{
    Renderer renderer(false);
    Canvas canvas(CanvasSize * CanvasSize, Blue);
    Panel panel(PanelSize * PanelSize, Marker);
    CHECK(send(renderer, canvas, 0, panel) == PanelSize * PanelSize);
    int wrong = 0;
    for (int y = 0; y < PanelSize; ++y) {
        for (int x = 0; x < PanelSize; ++x) {
            wrong += at(panel, x, y) != (inside(x, y) ? Blue : 0);
        }
    }
    CHECK(wrong == 0);
    // The corners of the picture are on the glass: nothing of the apps is cut.
    for (const int y : {Margin, Margin + PictureSize - 1}) {
        CHECK(inside(Margin, y) && inside(Margin + PictureSize - 1, y));
    }

    // Then only the picture, until something changes at an edge.
    CHECK(send(renderer, canvas, 0, panel) == PictureSize * PictureSize);
    fill(canvas, 100, 100, 40, 40, Red);
    CHECK(send(renderer, canvas, 0, panel) == PictureSize * PictureSize);
    CHECK(at(panel, 233, 233) == Red);
    fill(canvas, 0, 0, CanvasSize, 60, Green);
    CHECK(send(renderer, canvas, 0, panel) == PanelSize * (Margin + PictureSize));
    CHECK(at(panel, 233, 2) == Green && at(panel, 60, Margin + 20) == Green && at(panel, 233, 460) == Blue);
    CHECK(at(panel, 20, 233) == Blue && at(panel, 405, Margin + 20) == Green);
    renderer.forget();
    CHECK(send(renderer, canvas, 0, panel) == PanelSize * PanelSize);
}

void testRotations()
{
    // A corner of each color, and where it is seen.
    Canvas canvas(CanvasSize * CanvasSize, 0);
    fill(canvas, 0, 0, 120, 120, Red);
    fill(canvas, 120, 0, 120, 120, Green);
    fill(canvas, 0, 120, 120, 120, Blue);
    for (int rotation = 0; rotation < 4; ++rotation) {
        Renderer renderer(false);
        Panel panel(PanelSize * PanelSize, Marker);
        send(renderer, canvas, rotation, panel);
        int wrong = 0;
        for (int y = 0; y < PanelSize; ++y) {
            for (int x = 0; x < PanelSize; ++x) {
                const Point seen = toPicture({x, y}, rotation);
                if (!inside(x, y) || std::abs(seen.x - 233) < 4 || std::abs(seen.y - 233) < 4) {
                    continue;
                }
                const std::uint16_t expected = seen.y < 233 ? (seen.x < 233 ? Red : Green) : (seen.x < 233 ? Blue : 0);
                wrong += at(panel, x, y) != expected;
            }
        }
        CHECK(wrong == 0);
    }
    for (int rotation = 0; rotation < 4; ++rotation) {
        Point point{10, 100};
        for (int count = 0; count < 4; ++count) {
            point = toPicture(point, rotation);
        }
        CHECK(point.x == 10 && point.y == 100);
    }
}

void testSwapped()
{
    std::mt19937 random(7);
    Canvas canvas(CanvasSize * CanvasSize);
    Canvas swapped(canvas.size());
    for (std::size_t index = 0; index < canvas.size(); ++index) {
        canvas[index]  = static_cast<std::uint16_t>(random());
        swapped[index] = static_cast<std::uint16_t>(canvas[index] << 8 | canvas[index] >> 8);
    }
    Renderer first(false);
    Renderer second(true);
    Panel panel(PanelSize * PanelSize);
    Panel other(PanelSize * PanelSize);
    send(first, canvas, 1, panel);
    send(second, swapped, 1, other);
    int wrong = 0;
    for (std::size_t index = 0; index < panel.size(); ++index) {
        wrong += panel[index] != static_cast<std::uint16_t>(other[index] << 8 | other[index] >> 8);
    }
    CHECK(wrong == 0);
}

// A gradient stays one, within a step of each part of the color.
void testBlend()
{
    Canvas canvas(CanvasSize * CanvasSize);
    for (int y = 0; y < CanvasSize; ++y) {
        for (int x = 0; x < CanvasSize; ++x) {
            canvas[y * CanvasSize + x] = static_cast<std::uint16_t>((x * 31 / 239) << 11 | (y * 63 / 239) << 5);
        }
    }
    Renderer renderer(false);
    Panel panel(PanelSize * PanelSize);
    send(renderer, canvas, 0, panel);
    int wrong = 0;
    for (int y = 0; y < PictureSize; ++y) {
        for (int x = 0; x < PictureSize; ++x) {
            const std::uint16_t color = at(panel, Margin + x, Margin + y);
            wrong += std::abs((color >> 11) - x * 31 / 329) > 1 || std::abs((color >> 5 & 63) - y * 63 / 329) > 1;
            wrong += (color & 31) != 0;
        }
    }
    CHECK(wrong == 0);
}

void testBackground()
{
    std::array<std::uint16_t, CanvasSize> edge;
    std::array<std::uint16_t, CanvasSize> colors;
    const auto all = [&colors](std::uint16_t color) {
        return std::all_of(colors.begin(), colors.end(), [color](std::uint16_t value) { return value == color; });
    };
    // Something that crosses the edge, also at its end, does not go on.
    edge.fill(Blue);
    std::fill(edge.begin() + 60, edge.begin() + 90, Red);
    std::fill(edge.begin(), edge.begin() + 12, Green);
    backgroundOf(edge.data(), colors.data());
    CHECK(all(Blue));
    // The background between large shapes is still the background.
    edge.fill(Red);
    for (int start = 0; start < CanvasSize; start += 60) {
        std::fill(edge.begin() + start, edge.begin() + start + 32, Blue);
    }
    backgroundOf(edge.data(), colors.data());
    CHECK(all(Blue));
    // A card of a list that goes beyond the edge, and one that does not leave a background.
    edge.fill(Green);
    std::fill(edge.begin() + 28, edge.begin() + 212, Blue);
    backgroundOf(edge.data(), colors.data());
    CHECK(all(Green));
    edge.fill(Green);
    std::fill(edge.begin() + 4, edge.begin() + 236, Blue);
    backgroundOf(edge.data(), colors.data());
    CHECK(all(Blue));
    // Sky and ground.
    edge.fill(Green);
    std::fill(edge.begin(), edge.begin() + 140, Blue);
    backgroundOf(edge.data(), colors.data());
    CHECK(colors == edge);
    // A gradient has no parts.
    for (int index = 0; index < CanvasSize; ++index) {
        edge[index] = static_cast<std::uint16_t>((index * 63 / 239) << 5);
    }
    backgroundOf(edge.data(), colors.data());
    CHECK(colors == edge);
    // Whatever it is, it ends, with colors of the edge.
    std::mt19937 random(11);
    for (int round = 0; round < 300; ++round) {
        for (auto& color : edge) {
            color = static_cast<std::uint16_t>(random() % (round % 7 + 2) * 0x1863);
        }
        backgroundOf(edge.data(), colors.data());
        for (const auto color : colors) {
            CHECK(std::find(edge.begin(), edge.end(), color) != edge.end());
        }
    }
}

// A picture that goes on beside the canvas, and that no rotation leaves the same.
std::uint16_t wideColor(int x, int y)
{
    return static_cast<std::uint16_t>(((x + SideWidth) / 12) << 11 | (y / 4) << 5 | (x + y + SideWidth) / 18);
}

void testWide()
{
    Canvas canvas(CanvasSize * CanvasSize);
    std::vector<std::uint16_t> left(SideWidth * CanvasSize);
    std::vector<std::uint16_t> right(SideWidth * CanvasSize);
    for (int y = 0; y < CanvasSize; ++y) {
        for (int x = 0; x < CanvasSize; ++x) {
            canvas[y * CanvasSize + x] = wideColor(x, y);
        }
        for (int x = 0; x < SideWidth; ++x) {
            left[y * SideWidth + x]  = wideColor(x - SideWidth, y);
            right[y * SideWidth + x] = wideColor(x + CanvasSize, y);
        }
    }
    Renderer renderer(false);
    std::vector<std::uint16_t> pixels(StripPixels);
    std::array<Panel, 4> panels;
    for (int rotation = 0; rotation < 4; ++rotation) {
        auto& panel = panels[static_cast<std::size_t>(rotation)];
        panel.assign(PanelSize * PanelSize, Marker);
        Strip strip;
        int sent = 0;
        renderer.beginWide(canvas.data(), left.data(), right.data(), rotation);
        while (renderer.next(pixels.data(), strip)) {
            CHECK(strip.y % 2 == 0 && strip.height % 2 == 0 && strip.width == PanelSize);
            std::copy_n(pixels.begin(), strip.width * strip.height, panel.begin() + strip.y * PanelSize);
            sent += strip.width * strip.height;
        }
        CHECK(sent == PanelSize * PanelSize);
    }
    int wrong = 0;
    int far   = 0;
    for (int y = 0; y < PanelSize; ++y) {
        for (int x = 0; x < PanelSize; ++x) {
            const auto color = at(panels[0], x, y);
            if (!inside(x, y)) {
                wrong += color != 0;
                continue;
            }
            if (y >= Margin && y < Margin + PictureSize) {
                const int seen_x = ((x - Margin) * CanvasSize + SideWidth * PictureSize) / PictureSize - SideWidth;
                const int seen_y = (y - Margin) * CanvasSize / PictureSize;
                const auto real  = wideColor(seen_x, seen_y);
                far += std::abs((color >> 11) - (real >> 11)) > 1 ||
                       std::abs((color >> 5 & 63) - (real >> 5 & 63)) > 1 || std::abs((color & 31) - (real & 31)) > 1;
            }
            for (int rotation = 1; rotation < 4; ++rotation) {
                const auto seen  = toPicture({x, y}, rotation);
                const auto same  = at(panels[0], seen.x, seen.y);
                const auto other = at(panels[static_cast<std::size_t>(rotation)], x, y);
                wrong += std::abs((same >> 11) - (other >> 11)) > 1 ||
                         std::abs((same >> 5 & 63) - (other >> 5 & 63)) > 1 || std::abs((same & 31) - (other & 31)) > 1;
            }
        }
    }
    CHECK(wrong == 0);
    CHECK(far == 0);
    // The usual picture after it is sent whole.
    Panel panel(PanelSize * PanelSize, Marker);
    CHECK(send(renderer, canvas, 0, panel) == PanelSize * PanelSize);
}

}  // namespace

int main()
{
    testWhole();
    testRotations();
    testSwapped();
    testBlend();
    testBackground();
    testWide();
    return finish();
}
