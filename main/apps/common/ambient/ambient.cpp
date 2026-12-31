/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "ambient.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/common/faces/faces.h>
#include <apps/common/gfx/canvas.h>
#include <cstdlib>
#include <hal/hal.h>
#include <memory>
#include <mooncake_log.h>
#include <optional>
#include <string>

namespace {

constexpr char Tag[]              = "Ambient";
constexpr char SavedKey[]         = "always_on";
constexpr std::uint32_t RefreshMs = 1000;
// What is left is for the alarms.
constexpr int LowestBattery = 10;

std::optional<ambient::Mode> chosen;
std::unique_ptr<gfx::Canvas> canvas;
bool refused             = false;
int shown_minute         = -1;
std::uint32_t checked_at = 0;

bool isWanted()
{
    using ambient::Mode;
    if (ambient::mode() == Mode::Off) {
        return false;
    }
    const bool on_battery = GetHAL().getPowerSource() == PowerSource::Battery;
    return !on_battery || (ambient::mode() == Mode::Always && GetHAL().getBatteryLevel() > LowestBattery);
}

}  // namespace

namespace ambient {

Mode mode()
{
    if (!chosen) {
        const int saved = std::atoi(GetHAL().loadAppText(SavedKey).c_str());
        chosen          = static_cast<Mode>(std::clamp(saved, 0, static_cast<int>(Mode::Count) - 1));
    }
    return *chosen;
}

bool setMode(Mode mode)
{
    if (!GetHAL().saveAppText(SavedKey, mode == Mode::Off ? "" : std::to_string(static_cast<int>(mode)))) {
        return false;
    }
    chosen = mode;
    return true;
}

void update(std::uint32_t now)
{
    auto& hal = GetHAL();
    if (now - checked_at >= RefreshMs) {
        checked_at = now;
        hal.setAmbient(!refused && isWanted());
    } else if (!hal.isAmbient() || canvas != nullptr) {
        if (!hal.isAmbient()) {
            canvas.reset();
        }
        return;
    }
    if (!hal.isAmbient()) {
        canvas.reset();
        return;
    }
    if (canvas == nullptr) {
        // The one of the app keeps its picture.
        canvas       = gfx::Canvas::make(true, hal.gfxCanvas().getColorDepth());
        shown_minute = -1;
        if (canvas == nullptr) {
            mclog::tagWarn(Tag, "no memory");
            refused = true;
            hal.setAmbient(false);
            return;
        }
    }
    const auto moment = faces::now(now);
    const int minute  = moment.valid ? moment.time.minute : 60;
    if (minute != shown_minute) {
        shown_minute = minute;
        faces::drawThin(*canvas, moment);
        hal.presentAmbient(*canvas);
    }
}

}  // namespace ambient
