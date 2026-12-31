/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <apps/common/touch_scroll/touch_scroll.h>

using view::ScrolledRows;
using view::TouchScroll;

namespace {

using Axis = TouchKeys::Axis;

struct Page {
    TouchKeys keys;
    TouchScroll scroll;
    float place       = 0.0F;
    float length      = 1000.0F;
    std::uint32_t now = 1000;
    int moves         = 0;
    int caught        = 0;
    std::uint8_t down = 0;

    void step(bool touched, int x, int y, std::uint32_t time = 20)
    {
        now += time;
        down |= keys.update(touched, x, y, now);
        const auto event = scroll.update(keys.takeDrag(Axis::Down, now), place, length, now);
        if (event == TouchScroll::Event::Moved) {
            place = scroll.position();
            ++moves;
        } else if (event == TouchScroll::Event::Caught) {
            keys.catchFinger();
            ++caught;
        }
    }
    void rest(int steps)
    {
        for (int index = 0; index < steps; ++index) {
            step(false, 0, 0);
        }
    }
};

}  // namespace

int main()
{
    for (const std::uint32_t cycle : {8U, 20U, 45U}) {
        // It stays under the finger, and stays there when the finger stops before leaving.
        Page page;
        page.rest(5);
        for (int y = 400; y >= 200; y -= 10) {
            page.step(true, 233, y, cycle);
        }
        CHECK(page.place > 170.0F && page.place <= 190.0F);
        const float held = page.place;
        for (int index = 0; index < 20; ++index) {
            page.step(true, 233, 200, cycle);
        }
        CHECK(page.place == held);
        page.rest(50);
        CHECK(page.place == held && !page.scroll.isActive());
        CHECK(page.down == 0);

        // Thrown, it goes on, always slower, and stops.
        for (int y = 400; y >= 300; y -= 20) {
            page.step(true, 233, y, cycle);
        }
        page.step(false, 0, 0, cycle);
        const float left = page.place;
        page.rest(4);
        const float later = page.place;
        CHECK(later > left);
        page.rest(4);
        CHECK(page.place - later < later - left);
        page.rest(200);
        CHECK(!page.scroll.isActive() && page.place > later);
        CHECK(page.down == 0);

        // It does not remain beyond its ends.
        for (int pull = 0; pull < 3; ++pull) {
            for (int y = 60; y <= 400; y += 40) {
                page.step(true, 233, y, cycle);
                CHECK(page.place >= -TouchScroll::LongestPull);
            }
            page.rest(100);
        }
        CHECK(page.place == 0.0F && !page.scroll.isActive() && page.down == 0);
    }

    // A finger that stops it is not a press. The next one is.
    Page page;
    for (int y = 400; y >= 200; y -= 25) {
        page.step(true, 233, y);
    }
    page.rest(3);
    CHECK(page.scroll.isActive());
    page.step(true, 233, 233);
    page.step(true, 233, 233);
    CHECK(page.caught == 1);
    const float stopped = page.place;
    for (int index = 0; index < 30; ++index) {
        page.step(true, 233, 233);
    }
    page.rest(20);
    CHECK(page.place == stopped && page.down == 0 && !page.scroll.isActive());
    page.step(true, 233, 233);
    page.step(true, 233, 233);
    page.rest(10);
    CHECK(page.down == TouchKeys::Ok);

    // Across a page that goes up and down the finger still turns pages.
    page.down = 0;
    for (int x = 300; x >= 200; x -= 20) {
        page.step(true, x, 233);
    }
    page.rest(10);
    CHECK((page.down & TouchKeys::Next) != 0 && page.place == stopped);

    // Nobody asks any more: the same movement is a button again.
    page.down = 0;
    page.now += 1000;
    page.keys.update(false, 0, 0, page.now);
    for (int y = 300; y >= 200; y -= 20) {
        page.now += 20;
        page.down |= page.keys.update(true, 233, y, page.now);
    }
    CHECK(page.down == TouchKeys::Next);

    // Every row has its place, in long and in short lists, and is in sight.
    for (int count = 1; count <= 40; ++count) {
        constexpr float Pitch = 68.0F;
        ScrolledRows rows;
        rows.first      = 70.0F;
        rows.last       = rows.first + Pitch * static_cast<float>(count - 1);
        rows.page       = std::max(0.0F, rows.last + 44.0F - 240.0F);
        int reached     = -1;
        bool in_order   = true;
        bool in_sight   = true;
        const int whole = static_cast<int>(rows.length());
        for (int position = 0; position <= whole; ++position) {
            const float center = rows.centerAt(static_cast<float>(position));
            const int row      = static_cast<int>(std::lround((center - rows.first) / Pitch));
            const float top    = rows.pageAt(static_cast<float>(position));
            in_order           = in_order && (row == reached || row == reached + 1);
            reached            = row;
            const float y      = rows.first + Pitch * static_cast<float>(row) - top;
            in_sight           = in_sight && y >= 28.0F && y <= 232.0F;
        }
        CHECK(in_order && in_sight && reached == count - 1);
        CHECK(rows.pageAt(-10.0F) == -10.0F);
        CHECK(std::abs(rows.positionOf(rows.page, rows.last) - rows.length()) < 0.01F);
    }
    return finish();
}
