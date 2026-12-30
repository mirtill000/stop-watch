/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <algorithm>
#include <cmath>
#include <hal/round_screen.h>
#include <random>
#include <vector>

namespace {

using namespace round_screen;
constexpr std::uint16_t Blue   = 0x001F;
constexpr std::uint16_t Marker = 0x1234;

using Pixels = std::vector<std::uint16_t>;

bool inside(int x, int y)
{
    const int dx = 2 * x + 1 - PanelSize;
    const int dy = 2 * y + 1 - PanelSize;
    return dx * dx + dy * dy <= PanelSize * PanelSize;
}

// What was never sent is black: the glass does not show it.
Pixels send(Renderer& renderer, const Pixels& canvas, int rotation, bool backwards = false)
{
    Pixels panel(static_cast<std::size_t>(PanelSize) * PanelSize, 0);
    Pixels pixels(StripPixels);
    renderer.begin(canvas.data(), rotation);
    for (int count = 0; count < StripCount; ++count) {
        std::fill(pixels.begin(), pixels.end(), Marker);
        const auto strip = renderer.fill(backwards ? StripCount - 1 - count : count, pixels.data());
        // What the panel wants.
        CHECK(strip.x % 2 == 0 && strip.y % 2 == 0 && strip.width % 2 == 0 && strip.height % 2 == 0);
        CHECK(strip.width > 0 && strip.height > 0 && strip.x >= 0 && strip.x + strip.width <= PanelSize);
        CHECK(strip.y >= 0 && strip.y + strip.height <= PanelSize);
        CHECK(static_cast<std::size_t>(strip.width) * strip.height <= StripPixels);
        for (int row = 0; row < strip.height; ++row) {
            std::copy_n(pixels.begin() + row * strip.width, strip.width,
                        panel.begin() + (strip.y + row) * PanelSize + strip.x);
        }
    }
    return panel;
}

int difference(std::uint16_t first, std::uint16_t second)
{
    return std::max({std::abs((first >> 11) - (second >> 11)), std::abs((first >> 5 & 63) - (second >> 5 & 63)),
                     std::abs((first & 31) - (second & 31))});
}

void testWhole()
{
    Renderer renderer(false);
    const auto panel = send(renderer, Pixels(BufferPixels, Blue), 0);
    int wrong        = 0;
    for (int y = 0; y < PanelSize; ++y) {
        for (int x = 0; x < PanelSize; ++x) {
            wrong += panel[y * PanelSize + x] != (inside(x, y) ? Blue : 0);
        }
    }
    CHECK(wrong == 0);
    // The corners of the square are on the glass: no text is cut.
    constexpr int Start = (PanelSize - PictureSize) / 2;
    CHECK(inside(Start, Start) && inside(PanelSize - 1 - Start, PanelSize - 1 - Start));
}

// A picture that no rotation leaves the same, and that changes slowly.
std::uint16_t colorAt(float x, float y)
{
    return static_cast<std::uint16_t>(static_cast<int>(x / 11) << 11 | static_cast<int>(y / 6) << 5 |
                                      static_cast<int>((x + y) / 22));
}

void testPlaces()
{
    Pixels canvas(BufferPixels);
    for (int y = 0; y < BufferSize; ++y) {
        for (int x = 0; x < BufferSize; ++x) {
            canvas[y * BufferSize + x] = colorAt(static_cast<float>(x), static_cast<float>(y));
        }
    }
    Renderer renderer(false);
    const auto straight = send(renderer, canvas, 0);
    CHECK(send(renderer, canvas, 0, true) == straight);
    int far = 0;
    for (int y = 0; y < PanelSize; ++y) {
        for (int x = 0; x < PanelSize; ++x) {
            if (inside(x, y)) {
                const auto place = [](int panel) {
                    return (static_cast<float>(panel) + 0.5F - PanelSize / 2.0F) * CanvasSize / PictureSize +
                           BufferSize / 2.0F - 0.5F;
                };
                far += difference(straight[y * PanelSize + x], colorAt(place(x), place(y))) > 1;
            }
        }
    }
    CHECK(far == 0);
    for (int rotation = 1; rotation < 4; ++rotation) {
        const auto turned = send(renderer, canvas, rotation);
        CHECK(send(renderer, canvas, rotation, true) == turned);
        int wrong = 0;
        for (int y = 0; y < PanelSize; ++y) {
            for (int x = 0; x < PanelSize; ++x) {
                const auto seen = toPicture({x, y}, rotation);
                wrong += difference(turned[y * PanelSize + x], straight[seen.y * PanelSize + seen.x]) > 1;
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

void testTouchPlaces()
{
    using round_screen::fromCanvas;
    using round_screen::toCanvas;
    CHECK(toCanvas({233, 233}).x == 120 && toCanvas({233, 233}).y == 120);
    // The edges of the glass, in the margin of the canvas.
    CHECK(toCanvas({0, 465}).x == -50 && toCanvas({0, 465}).y == 289);
    for (int place = -40; place < 280; ++place) {
        const auto back = toCanvas(fromCanvas({place, place}));
        CHECK(std::abs(back.x - place) <= 1 && back.x == back.y);
    }
}

void testSwapped()
{
    const auto swap = [](Pixels pixels) {
        for (auto& color : pixels) {
            color = static_cast<std::uint16_t>(color << 8 | color >> 8);
        }
        return pixels;
    };
    std::mt19937 random(7);
    Pixels canvas(BufferPixels);
    std::generate(canvas.begin(), canvas.end(), [&]() { return static_cast<std::uint16_t>(random()); });
    Renderer first(false);
    Renderer second(true);
    CHECK(send(second, swap(canvas), 1) == swap(send(first, canvas, 1)));
}

}  // namespace

int main()
{
    testWhole();
    testPlaces();
    testSwapped();
    testTouchPlaces();
    return finish();
}
