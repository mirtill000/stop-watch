/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "angle.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <hal/hal.h>

namespace view {

// A protractor: the angle from a position chosen with OK.
class AngleView {
public:
    void setImuData(const ImuData& data)
    {
        _meter.update({data.accelX, data.accelY, data.accelZ});
    }
    void setZero()
    {
        _meter.setZero();
    }
    void draw(gfx::Canvas& canvas) const;

private:
    AngleMeter _meter;
};

}  // namespace view
