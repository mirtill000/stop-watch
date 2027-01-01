/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <hal/touch_keys.h>
#include <hal/touch_samples.h>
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

    // A part that is touched for its place: no button there, buttons and swipes as always.
    finger.keys.setImmediate(false);
    finger.keys.setTapArea({100, 100}, {360, 360});
    CHECK(!finger.keys.takeTap());
    finger.stay(130, 200, 50);
    finger.up();
    auto tap = finger.keys.takeTap();
    CHECK(tap && tap->x == 130 && tap->y == 200 && finger.take().empty() && !finger.keys.takeTap());
    finger.stay(350, 110, 600);
    CHECK(finger.down == 0);
    finger.up();
    tap = finger.keys.takeTap();
    CHECK(tap && tap->x == 350 && tap->y == 110 && finger.take().empty());
    finger.stay(60, 233, 50);
    finger.up();
    finger.stay(233, 420, 50);
    finger.up();
    CHECK(finger.take() == "po" && !finger.keys.takeTap());
    finger.move(233, 233, 160, 233, 4);
    finger.up();
    CHECK(finger.take() == "n" && !finger.keys.takeTap());
    // One that is not taken does not wait for the next time.
    finger.stay(200, 200, 50);
    finger.up();
    finger.keys.setTapArea({0, 0}, {-1, -1});
    CHECK(!finger.keys.takeTap());
    finger.stay(200, 200, 50);
    finger.up();
    CHECK(finger.take() == "o" && !finger.keys.takeTap());

    // A finger that slides a little is still a press, where it settled: not where it landed or where it rolled away.
    finger.keys.setTapArea({0, 0}, {465, 465});
    finger.stay(200, 200, 10);
    finger.move(206, 212, 210, 220, 1);
    finger.stay(211, 222, 60);
    finger.stay(222, 240, 10);
    finger.up();
    tap = finger.keys.takeTap();
    CHECK(tap && std::abs(tap->x - 211) <= 1 && std::abs(tap->y - 222) <= 2 && finger.take().empty());
    // One reading is enough, and one that is wrong does not count.
    finger.stay(300, 310, 10);
    finger.up();
    tap = finger.keys.takeTap();
    CHECK(tap && tap->x == 300 && tap->y == 310);
    finger.stay(300, 310, 50);
    finger.stay(250, 265, 10);
    finger.stay(300, 310, 40);
    finger.up();
    tap = finger.keys.takeTap();
    CHECK(tap && tap->x == 300 && tap->y == 310 && finger.take().empty());

    // Followed: however far it goes, and it tells where it is.
    finger.keys.setTapArea({0, 0}, {465, 465}, true);
    CHECK(!finger.keys.finger().touching);
    finger.move(100, 100, 400, 300, 20);
    finger.stay(400, 300, 60);
    CHECK(finger.keys.finger().touching && finger.keys.finger().place.x == 400 && !finger.keys.takeTap());
    finger.up();
    tap = finger.keys.takeTap();
    CHECK(!finger.keys.finger().touching && tap && tap->x == 400 && tap->y == 300 && finger.take().empty());

    // Only the buttons in standby: neither a finger that comes, nor one that was there before it ended.
    finger.keys.setTapArea({0, 0}, {-1, -1});
    finger.keys.setLocked(true);
    finger.stay(233, 233, 300);
    finger.up();
    finger.move(400, 233, 60, 233, 6);
    CHECK(finger.take().empty() && !finger.keys.isTouched());
    finger.keys.setLocked(false);
    finger.stay(60, 233, 400);
    CHECK(finger.take().empty());
    finger.up(50);
    finger.stay(60, 233, 50);
    finger.up();
    CHECK(finger.take() == "p");

    // A press that came and went between two pictures, with more than one reading.
    TouchKeys keys;
    keys.setImmediate(true);
    keys.begin(1000);
    keys.feed(true, 430, 233, 960);
    keys.feed(true, 430, 233, 970);
    keys.feed(false, 0, 0, 980);
    CHECK(keys.keys(1000) == TouchKeys::Next);
    keys.begin(1060);
    keys.keys(1060);
    keys.begin(1120);
    CHECK(keys.keys(1120) == 0);
    // Two of them are two.
    for (const std::uint32_t at : {1130U, 1160U}) {
        keys.feed(true, 30, 233, at);
        keys.feed(false, 0, 0, at + 10);
    }
    int presses = 0;
    bool before = false;
    for (std::uint32_t now = 1180; now < 1700; now += 30) {
        keys.begin(now);
        const bool down = keys.keys(now) == TouchKeys::Prev;
        presses += down && !before ? 1 : 0;
        before = down;
    }
    CHECK(presses == 2);

    // Too many readings: the last place, and every time it came or went.
    TouchSamples samples;
    for (int index = 0; index < 100; ++index) {
        samples.add({true, index, 0, static_cast<std::uint32_t>(index)});
    }
    samples.add({false, 0, 0, 100});
    CHECK(samples.size() == TouchSamples::Capacity && !(samples.end() - 1)->touched && (samples.end() - 2)->x == 99);

    // The display went to sleep under the finger.
    finger.keys.setImmediate(false);
    finger.stay(233, 233, 300);
    finger.keys.reset();
    finger.up();
    CHECK(finger.down == 0 && finger.take() == "o");
    return finish();
}
