/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "check.h"

#include <apps/common/frame_log/sharpness.h>

namespace {

using frame_log::Sharpness;

// How many of them tell that it is slow.
int play(Sharpness& sharpness, int pictures, std::uint32_t milliseconds)
{
    int slow = 0;
    for (int picture = 0; picture < pictures; ++picture) {
        slow += sharpness.add(milliseconds) ? 1 : 0;
    }
    return slow;
}

}  // namespace

int main()
{
    {
        Sharpness quick;
        quick.begin();
        CHECK(play(quick, 5000, 30) == 0);
        CHECK(quick.sharp(true));
        // A pause, or the first picture of a round.
        quick.add(900);
        CHECK(play(quick, 200, 30) == 0);
        CHECK(quick.sharp(true));
    }
    {
        Sharpness slow;
        slow.begin();
        CHECK(play(slow, Sharpness::Counted, 40) == 0);
        CHECK(slow.sharp(true));
        CHECK(play(slow, 1, 40) == 1);
        CHECK(!slow.sharp(true));
        CHECK(slow.sharp(false));
        // Told once, and remembered in the next round even if it is now quick.
        slow.begin();
        CHECK(play(slow, 500, 10) == 0);
        CHECK(!slow.sharp(true));
    }
    {
        // Short rounds are counted each from its start.
        Sharpness rounds;
        for (int round = 0; round < 10; ++round) {
            rounds.begin();
            CHECK(play(rounds, 30, 40) == 0);
        }
        CHECK(rounds.sharp(true));
    }
    {
        // One out of three is slow.
        Sharpness mixed;
        mixed.begin();
        int slow = 0;
        for (int picture = 0; picture < 600; ++picture) {
            slow += mixed.add(picture % 3 == 0 ? 60 : 20) ? 1 : 0;
        }
        CHECK(slow == 0);
    }
    return finish();
}
