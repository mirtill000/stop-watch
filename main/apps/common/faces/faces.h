/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>
#include <hal/hal.h>
#include <optional>
#include <string>

namespace gfx {
class Canvas;
}

// The time on the whole glass, on black: for the app Watch, the standby and the display that is always on.
namespace faces {

enum class Face : std::uint8_t {
    Analog,
    Digital,
    Rings,
    // As the clocks of the railway stations.
    Station,
    Count,
};
inline constexpr const char* Names[] = {"Analog", "Digital", "Rings", "Station"};

struct Moment {
    DateTime time;
    // Milliseconds of the second that is running: the clock chip only counts whole ones.
    int millisecond = 0;
    bool valid    = false;
    bool allDay   = true;
    int battery   = 0;
    bool charging = false;
    // Minutes to the next alarm, and its time.
    std::optional<int> alarmIn;
    std::string alarm;
    // Of the timer that ends first, from 1 when it starts to 0.
    std::optional<float> timer;
    std::string timerLeft;
};

Moment now(std::uint32_t milliseconds);

// It moves all the time, not once in a second.
constexpr bool isSmooth(Face face)
{
    return face == Face::Station;
}

void draw(gfx::Canvas& canvas, Face face, const Moment& moment);
// Only thin digits, a little away each minute.
void drawThin(gfx::Canvas& canvas, const Moment& moment);

// The one that was chosen in the app Watch.
Face chosen();
bool choose(Face face);

}  // namespace faces
