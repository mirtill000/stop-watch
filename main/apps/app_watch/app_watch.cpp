/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "app_watch.h"

#include <M5GFX.h>
#include <apps/app_alarms/alarm_service.h>
#include <apps/common/audio/audio.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/look/look.h>
#include <assets/assets.h>
#include <hal/hal.h>
#include <mooncake_log.h>

namespace {

constexpr std::uint32_t BackgroundColor = 0x26324A;
// Of a hand that does not stop at each second.
constexpr std::uint32_t SmoothMs = 50;

}  // namespace

AppWatch::AppWatch() : _theme_color(BackgroundColor)
{
    auto& app_info    = setAppInfo();
    app_info.name     = "Watch";
    app_info.icon     = const_cast<gfx_image_dsc_t*>(&image_app_watch);
    app_info.userData = &_theme_color;
}

void AppWatch::onCreate()
{
    mclog::tagInfo(getAppInfo().name, "on create");
}

void AppWatch::onOpen()
{
    mclog::tagInfo(getAppInfo().name, "on open");
    // The faces are already on black.
    look::useAppColors(false);

    if (!GetHAL().setDisplayRenderer(DisplayRenderer::Gfx)) {
        mclog::tagError(getAppInfo().name, "failed to activate GFX renderer");
        close();
        return;
    }
    _key_manager = {};
    _face        = faces::chosen();
    _dirty       = true;
}

void AppWatch::step(int direction)
{
    constexpr int Count = static_cast<int>(faces::Face::Count);
    _face               = static_cast<faces::Face>((static_cast<int>(_face) + direction + Count) % Count);
    _dirty              = true;
    if (!faces::choose(_face)) {
        mclog::tagWarn(getAppInfo().name, "failed to save the face");
    }
}

void AppWatch::onRunning()
{
    // The alarm draws over everything.
    if (alarms::service().waiting()) {
        _dirty = true;
        return;
    }
    switch (_key_manager.update()) {
        case input::KeyEvent::Home:
            audio::play_ui_sfx(audio::UiSfx::Back);
            close();
            return;
        case input::KeyEvent::Next:
        case input::KeyEvent::OkPressed:
            step(1);
            break;
        case input::KeyEvent::Previous:
            step(-1);
            break;
        default:
            break;
    }
    DateTime time;
    GetHAL().getDateTime(time);
    const std::uint32_t now = GetHAL().millis();
    const bool moves        = faces::isSmooth(_face) && now - _drawn_at >= SmoothMs;
    if (_dirty || moves || time.second != _drawn_second) {
        _drawn_at     = now;
        _dirty        = false;
        _drawn_second = time.second;
        faces::draw(GetHAL().gfxCanvas(), _face, faces::now(now));
        GetHAL().presentGfx();
    }
}

void AppWatch::onClose()
{
    mclog::tagInfo(getAppInfo().name, "on close");
}
