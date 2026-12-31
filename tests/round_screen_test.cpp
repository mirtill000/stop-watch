/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <algorithm>
#include <array>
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
Pixels send(Renderer& renderer, const Pixels& canvas, int rotation, bool backwards = false, bool dense = false,
            const EdgeLight& edge = {})
{
    Pixels panel(static_cast<std::size_t>(PanelSize) * PanelSize, 0);
    // As the buffers of the display: two pixels at once.
    alignas(4) static std::array<std::uint16_t, StripPixels> pixels;
    renderer.begin(canvas.data(), rotation, dense, edge);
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

// Only what changed is sent, and the panel is always as if everything were.
void testShown(bool dense)
{
    const int side = dense ? PanelSize : BufferSize;
    std::mt19937 random(11);
    const auto below = [&](int limit) { return static_cast<int>(random() % static_cast<unsigned>(limit)); };
    for (int rotation = 0; rotation < 4; ++rotation) {
        Shown shown;
        Renderer whole(false);
        std::array<Renderer, 2> partial{Renderer(false, &shown), Renderer(false, &shown)};
        Pixels canvas(static_cast<std::size_t>(side) * side, Blue);
        Pixels panel(static_cast<std::size_t>(PanelSize) * PanelSize, 0);
        alignas(4) static std::array<std::uint16_t, StripPixels> pixels;
        for (int picture = 0; picture < 60; ++picture) {
            // Nothing, a pixel, or a rectangle, that may be a color that is already there.
            const int width  = picture % 5 == 0 ? 0 : (picture % 5 == 1 ? 1 : 1 + below(side));
            const int height = picture % 5 == 1 ? 1 : 1 + below(side);
            const int left   = below(side);
            const int top    = below(side);
            const auto color = static_cast<std::uint16_t>(picture % 7 == 3 ? Blue : random());
            bool changed     = false;
            for (int y = top; y < std::min(side, top + height); ++y) {
                for (int x = left; x < std::min(side, left + width); ++x) {
                    changed              = changed || canvas[y * side + x] != color;
                    canvas[y * side + x] = color;
                }
            }
            if (picture == 40) {
                shown.forget();
                std::fill(panel.begin(), panel.end(), std::uint16_t{0});
            }
            int sent = 0;
            for (auto& renderer : partial) {
                renderer.begin(canvas.data(), rotation, dense);
            }
            for (int index = 0; index < StripCount; ++index) {
                const auto strip = partial[random() % 2].fill(index, pixels.data());
                CHECK(strip.x % 2 == 0 && strip.width % 2 == 0 && (strip.width == 0 || strip.width >= 8));
                CHECK(strip.x >= 0 && strip.x + strip.width <= PanelSize);
                sent += strip.width * strip.height;
                for (int row = 0; row < strip.height && strip.width > 0; ++row) {
                    std::copy_n(pixels.begin() + row * strip.width, strip.width,
                                panel.begin() + (strip.y + row) * PanelSize + strip.x);
                }
            }
            CHECK(panel == send(whole, canvas, rotation, false, dense));
            CHECK(changed || picture == 0 || picture == 40 || sent == 0);
            // A pixel costs a small part, also when it is on two strips.
            CHECK(picture % 5 != 1 || picture == 40 || sent <= 3 * StripRows * 32);
        }
    }
}

// A dense canvas is the panel, turned.
void testDense()
{
    std::mt19937 random(5);
    Pixels canvas(DensePixels);
    std::generate(canvas.begin(), canvas.end(), [&]() { return static_cast<std::uint16_t>(random()); });
    Renderer renderer(true);
    for (int rotation = 0; rotation < 4; ++rotation) {
        const auto panel = send(renderer, canvas, rotation, rotation == 2, true);
        int wrong        = 0;
        for (int y = 0; y < PanelSize; ++y) {
            for (int x = 0; x < PanelSize; ++x) {
                const auto from = toPicture({x, y}, rotation);
                wrong += panel[y * PanelSize + x] != (inside(x, y) ? canvas[from.y * PanelSize + from.x] : 0);
            }
        }
        CHECK(wrong == 0);
    }
}

// The ring is over the picture, starts at the top for who looks, and only its changes are sent.
void testEdge()
{
    constexpr std::uint16_t Red  = 0xF800;
    constexpr std::uint16_t Gray = 0x2104;
    for (int rotation = 0; rotation < 4; ++rotation) {
        for (const bool dense : {false, true}) {
            const Pixels canvas(dense ? DensePixels : BufferPixels, Blue);
            Shown shown;
            Renderer whole(true);
            Renderer partial(true, &shown);
            Pixels panel(static_cast<std::size_t>(PanelSize) * PanelSize, 0);
            alignas(4) static std::array<std::uint16_t, StripPixels> pixels;
            for (const int amount : {0, 180, 181, 185, 360, 361, 540, 700, 720, 720, 0, 5, -1}) {
                EdgeLight edge;
                edge.color  = amount < 0 ? 0 : Red;
                edge.track  = amount < 0 ? 0 : (amount == 540 ? Gray : 0);
                edge.amount = std::max(0, amount);
                partial.begin(canvas.data(), rotation, dense, edge);
                int sent = 0;
                for (int index = 0; index < StripCount; ++index) {
                    const auto strip = partial.fill(index, pixels.data());
                    sent += strip.width * strip.height;
                    for (int row = 0; row < strip.height && strip.width > 0; ++row) {
                        std::copy_n(pixels.begin() + row * strip.width, strip.width,
                                    panel.begin() + (strip.y + row) * PanelSize + strip.x);
                    }
                }
                CHECK(panel == send(whole, canvas, rotation, false, dense, edge));
                CHECK((amount != 181 && amount != 361) || sent < PanelSize * PanelSize / 10);
                if (amount == 180) {
                    // A quarter: the upper right, turned with the picture.
                    const auto at = [&](int x, int y) {
                        for (int py = 0; py < PanelSize; ++py) {
                            for (int px : {0, 1, 2, 3, 68, 69, 70, 71, 394, 395, 396, 397, 462, 463, 464, 465}) {
                                const auto seen = toPicture({px, py}, rotation);
                                if (seen.x == x && seen.y == y) {
                                    return panel[py * PanelSize + px];
                                }
                            }
                        }
                        return Marker;
                    };
                    const auto red = static_cast<std::uint16_t>(Red << 8 | Red >> 8);
                    CHECK(at(396, 70) == red);
                    CHECK(at(396, 395) == Blue && at(70, 70) == Blue && at(70, 395) == Blue);
                }
            }
            CHECK(panel == send(whole, canvas, rotation, false, dense));
        }
    }
}

}  // namespace

int main()
{
    testWhole();
    testPlaces();
    testSwapped();
    testShown(false);
    testShown(true);
    testDense();
    testEdge();
    testTouchPlaces();
    return finish();
}
