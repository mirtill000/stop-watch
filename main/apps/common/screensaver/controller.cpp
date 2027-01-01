/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "controller.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/look/look.h>
#include <apps/common/power_save/power_save.h>
#include <apps/common/screen_off/screen_off.h>
#include <assets/assets.h>
#include <hal/hal.h>
#include <mooncake_log.h>

namespace screensaver {

namespace {
constexpr std::uint32_t IdleTimeout = 30 * 1000;
// The light goes down slowly until then.
constexpr std::uint32_t FadeEnd = 5 * 60 * 1000;
// On battery it is shorter, with 30 pictures per second at most.
constexpr std::uint32_t BatteryFadeEnd = 2 * 60 * 1000;
constexpr std::uint32_t BatteryFrameMs = 33;

const lgfx::LVGLFont HintFont{&font_noto_sans_semibold_16};

void drawHint(gfx::Canvas& canvas)
{
    constexpr std::uint32_t Background = 0x3E4A63;
    canvas.fillSmoothRoundRect(30, 196, 180, 30, 15, Background);
    canvas.setTextSize(1);
    canvas.setTextDatum(lgfx::textdatum_t::middle_center);
    canvas.setFont(&HintFont);
    canvas.setTextColor(0xFFFFFFU);
    canvas.setBaseColor(Background);
    canvas.drawString("Press a button twice", 120, 211);
}
}  // namespace

Controller::~Controller()
{
    stop();
}

void Controller::stop()
{
    if (_fading) {
        screen_off::endFade();
        _fading = false;
    }
    if (_screensaver != nullptr) {
        _screensaver.reset();
        GetHAL().setCanvasDense(_was_dense);
    }
    _preview_mode = false;
    _hint         = false;
}

void Controller::begin(const Registration& registration, std::uint32_t now)
{
    auto& canvas = GetHAL().gfxCanvas();
    _was_dense   = canvas.isDense();
    _sharp       = registration.sharp && look::isSharp();
    _screensaver = registration.create();
    _sharpness.begin();
    GetHAL().setCanvasDense(_sharp && _sharpness.sharp(true));
    _screensaver->init(canvas.width(), canvas.height(), now);
}

void Controller::reset(std::uint32_t now)
{
    stop();
    _last_activity    = now;
    _awaiting_release = false;
}

bool Controller::preview(std::uint32_t now)
{
    reset(now);
    const auto& registration = find(GetHAL().deviceSettings().screensaver);
    if (registration.create == nullptr) {
        mclog::tagWarn("Screensaver", "preview skipped: screensaver is off");
        return false;
    }
    begin(registration, now);
    _preview_mode = true;
    mclog::tagInfo("Screensaver", "preview {}", registration.id);
    draw();
    return true;
}

// Fewer pixels when it takes too long. Between two pictures it may be waiting on purpose: only the work counts.
void Controller::draw()
{
    const std::uint32_t from = GetHAL().millis();
    auto& canvas             = GetHAL().gfxCanvas();
    GetHAL().setCanvasDense(_sharp && _sharpness.sharp(true));
    _screensaver->draw(canvas);
    if (_hint) {
        drawHint(canvas);
    }
    GetHAL().presentGfx();
    if (_sharpness.add(GetHAL().millis() - from)) {
        mclog::tagInfo("Screensaver", "slow: fewer pixels");
    }
}

bool Controller::update(std::uint32_t now, bool inputActive)
{
    if (inputActive) {
        _last_activity = now;
        if (active()) {
            stop();
            _awaiting_release = true;
            mclog::tagInfo("Screensaver", "wake");
        }
        return _awaiting_release;
    }
    if (_awaiting_release) {
        _last_activity    = now;
        _awaiting_release = false;
        return true;
    }

    const auto idle = now - _last_activity;
    bool redraw     = false;
    if (!active() && idle >= IdleTimeout) {
        const auto& registration = find(GetHAL().deviceSettings().screensaver);
        if (registration.create == nullptr) {
            return false;
        }
        begin(registration, now);
        redraw = true;
        mclog::tagInfo("Screensaver", "start {}", registration.id);
    }
    if (!active()) {
        return false;
    }
    if (screen_off::isOff()) {
        // Nobody sees it.
        return true;
    }
    if (!_preview_mode) {
        const bool saving = power_save::active();
        // A press alone does nothing, and somebody may be looking.
        const bool hint = GetHAL().wasPressIgnored();
        redraw          = redraw || hint != _hint;
        _hint           = hint;
        if (saving && !redraw && now - _updated_at < BatteryFrameMs) {
            return true;
        }
        _updated_at             = now;
        _fading                 = true;
        const std::uint32_t end = saving ? BatteryFadeEnd : FadeEnd;
        screen_off::fade(static_cast<float>(idle - IdleTimeout) / static_cast<float>(end - IdleTimeout));
    }
    if (_screensaver->update(now) || redraw) {
        draw();
    }
    return true;
}

}  // namespace screensaver
