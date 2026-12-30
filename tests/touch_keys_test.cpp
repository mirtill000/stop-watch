/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <hal/touch_keys.h>
#include <string>

namespace {

// Counts the presses, in order, looking at the buttons every few milliseconds.
class Finger {
public:
    explicit Finger(std::uint32_t cycle = 10) : _cycle(cycle)
    {
    }
    void stay(int x, int y, std::uint32_t time)
    {
        step(true, x, y, time);
    }
    void up(std::uint32_t time = 400)
    {
        step(false, 0, 0, time);
    }
    void move(int x1, int y1, int x2, int y2, int steps)
    {
        for (int index = 0; index <= steps; ++index) {
            step(true, x1 + (x2 - x1) * index / steps, y1 + (y2 - y1) * index / steps, _cycle);
        }
    }
    std::string take()
    {
        std::string text = presses;
        presses.clear();
        return text;
    }

    TouchKeys keys;
    std::uint8_t down     = 0;
    std::uint32_t held_ms = 0;
    std::string presses;

private:
    void step(bool touched, int x, int y, std::uint32_t time)
    {
        for (std::uint32_t passed = 0; passed < time; passed += _cycle) {
            _now += _cycle;
            const std::uint8_t before = down;
            down                      = keys.update(touched, x, y, _now);
            held_ms                   = down == 0 ? 0 : (down == before ? held_ms + _cycle : 0);
            if (down != 0 && down != before) {
                presses += down == TouchKeys::Ok ? 'o' : (down == TouchKeys::Prev ? 'p' : 'n');
            }
        }
    }
    std::uint32_t _cycle;
    std::uint32_t _now = 0;
};

}  // namespace

int main()
{
    for (const std::uint32_t cycle : {4U, 10U, 35U}) {
        Finger finger(cycle);
        // Short taps count too, one by one.
        for (const auto& [x, key] : {std::pair{40, "p"}, {233, "o"}, {430, "n"}}) {
            finger.stay(x, 233, 50);
            finger.up();
            CHECK(finger.take() == key);
        }
        finger.stay(430, 233, 50);
        finger.up(60);
        finger.stay(430, 233, 50);
        finger.up();
        CHECK(finger.take() == "nn");

        // Held as long as the finger is there.
        finger.stay(233, 233, 1000);
        CHECK(finger.held_ms >= 1000 - TouchKeys::DecideMs - 2 * cycle);
        CHECK(finger.take() == "o");
        finger.up(cycle);
        CHECK(finger.down == 0);
        // Small movements do not matter, nor do large ones once it is a press.
        finger.move(233, 233, 245, 240, 10);
        finger.stay(245, 240, 200);
        finger.move(245, 240, 20, 240, 10);
        finger.up();
        CHECK(finger.take() == "o");

        // Pages, wherever the finger starts.
        finger.move(233, 233, 180, 240, 2);
        finger.up();
        CHECK(finger.take() == "n");
        finger.move(40, 233, 95, 240, 2);
        finger.up();
        CHECK(finger.take() == "p");
        finger.move(233, 300, 230, 240, 2);
        finger.up();
        CHECK(finger.take() == "n");
        finger.move(233, 200, 230, 255, 2);
        finger.up();
        CHECK(finger.take() == "p");
    }

    // A long one.
    Finger finger;
    finger.move(420, 233, 60, 233, 12);
    finger.up(1000);
    CHECK(finger.take() == "nnnn");

    // In a game there is nothing to wait for.
    finger.keys.setImmediate(true);
    finger.stay(233, 233, 10);
    CHECK(finger.down == TouchKeys::Ok);
    finger.move(233, 233, 60, 233, 4);
    CHECK(finger.down == TouchKeys::Ok);
    finger.up(10);
    CHECK(finger.down == 0 && finger.take() == "o");

    // The display went to sleep under the finger.
    finger.keys.setImmediate(false);
    finger.stay(233, 233, 300);
    finger.keys.reset();
    finger.up();
    CHECK(finger.down == 0 && finger.take() == "o");
    return finish();
}
