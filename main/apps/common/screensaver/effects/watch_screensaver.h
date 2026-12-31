/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "../screensaver.h"

#include <apps/common/faces/faces.h>

namespace screensaver {

// The face of the app Watch.
class WatchScreensaver : public Screensaver {
public:
    void init(int width, int height, std::uint32_t now) override;
    bool update(std::uint32_t now) override;
    void draw(gfx::Canvas& canvas) const override;

private:
    faces::Face _face = faces::Face::Analog;
    faces::Moment _moment;
};

}  // namespace screensaver
