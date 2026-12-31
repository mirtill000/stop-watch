/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "watch_screensaver.h"

namespace screensaver {

void WatchScreensaver::init(int, int, std::uint32_t now)
{
    _face   = faces::chosen();
    _moment = faces::now(now);
}

bool WatchScreensaver::update(std::uint32_t now)
{
    DateTime time;
    if (GetHAL().getDateTime(time) == _moment.valid && time.second == _moment.time.second) {
        return false;
    }
    _moment = faces::now(now);
    return true;
}

void WatchScreensaver::draw(gfx::Canvas& canvas) const
{
    faces::draw(canvas, _face, _moment);
}

}  // namespace screensaver
