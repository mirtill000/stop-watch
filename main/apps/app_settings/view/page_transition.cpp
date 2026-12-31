/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "page_transition.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <algorithm>
#include <apps/common/gfx/canvas_pixels.h>
#include <apps/common/gfx/glass.h>
#include <cmath>
#include <cstring>
#include <hal/hal.h>

namespace {

constexpr int RootTravel  = 68;
constexpr int PanelExtra  = 42;
constexpr int PanelWidth  = glass::Size + PanelExtra;
constexpr int PanelRadius = 42;

constexpr float TransitionVisualDuration = 0.32F;
constexpr float TransitionBounce         = 0.10F;
constexpr std::uint32_t RenderIntervalMs = 16;

int roundToInt(float value)
{
    return static_cast<int>(std::lround(value));
}

}  // namespace

namespace settings::view {

PageTransition::PageTransition() = default;

PageTransition::~PageTransition() = default;

bool PageTransition::captureRoot()
{
    if (!ensureBuffers()) {
        return false;
    }
    copyCanvasTo(*_root_snapshot);
    return true;
}

bool PageTransition::capturePage()
{
    if (!_buffers_ready) {
        return false;
    }
    copyCanvasTo(*_page_snapshot);
    return true;
}

void PageTransition::beginPush(TransitionSurface surface, std::uint32_t backgroundColor)
{
    _direction             = Direction::Push;
    _page_surface          = surface;
    _page_background_color = backgroundColor;
    configureAnimation();
}

void PageTransition::beginPop(std::uint32_t backgroundColor)
{
    _direction             = Direction::Pop;
    _page_surface          = TransitionSurface::Snapshot;
    _page_background_color = backgroundColor;
    configureAnimation();
}

std::optional<PageTransition::Direction> PageTransition::update(std::uint32_t currentTime)
{
    if (!_active) {
        return std::nullopt;
    }

    _progress.update(static_cast<float>(currentTime) / 1000.0F);
    if (_last_render_time == 0 || currentTime - _last_render_time >= RenderIntervalMs || _progress.done()) {
        compose(_progress.directValue());
        GetHAL().presentGfx();
        _last_render_time = currentTime;
    }

    if (!_progress.done()) {
        return std::nullopt;
    }

    const Direction completed_direction = _direction;
    _active                             = false;
    return completed_direction;
}

bool PageTransition::active() const
{
    return _active;
}

void PageTransition::reset()
{
    _active           = false;
    _last_render_time = 0;
    _root_snapshot.reset();
    _page_snapshot.reset();
    _buffers_ready = false;
    _progress.pause();
}

bool PageTransition::ensureBuffers()
{
    if (_buffers_ready) {
        return true;
    }

    auto& canvas   = GetHAL().gfxCanvas();
    _root_snapshot = gfx::Canvas::like(canvas);
    _page_snapshot = gfx::Canvas::like(canvas);
    _buffers_ready = _root_snapshot != nullptr && _page_snapshot != nullptr;
    if (!_buffers_ready) {
        _root_snapshot.reset();
        _page_snapshot.reset();
    }
    return _buffers_ready;
}

void PageTransition::configureAnimation()
{
    auto& options          = _progress.springOptions();
    options.duration       = 0.0F;
    options.visualDuration = TransitionVisualDuration;
    options.bounce         = TransitionBounce;
    options.restDelta      = 0.002F;
    options.restSpeed      = 0.02F;
    _progress.delay        = 0.0F;
    _progress.teleport(0.0F);
    _progress         = 1.0F;
    _last_render_time = 0;
    _active           = true;
}

void PageTransition::compose(float progress)
{
    auto& canvas = GetHAL().gfxCanvas();
    const gfx::CanvasPixels<std::uint16_t> output(canvas);
    const gfx::CanvasPixels<std::uint16_t> root(*_root_snapshot);
    const gfx::CanvasPixels<std::uint16_t> page(*_page_snapshot);

    // How far each one is from its place, over the whole glass.
    const bool push           = _direction == Direction::Push;
    const int panel_x         = push ? glass::Last + 1 - roundToInt(PanelWidth * progress)
                                     : glass::First - PanelExtra + roundToInt(PanelWidth * progress);
    const int page_x          = roundToInt(glass::Size * (push ? 1.0F - progress : progress));
    const float root_progress = std::clamp(progress, 0.0F, 1.0F);
    const int root_x          = -roundToInt(RootTravel * (push ? root_progress : 1.0F - root_progress));
    const auto copy           = [&](const gfx::CanvasPixels<std::uint16_t>& from, int distance) {
        const int size  = output.last_x - output.first + 1;
        const int x     = roundToInt(static_cast<float>(distance) * canvas.scale());
        const int first = std::max(output.first, output.first + x);
        const int width = size - std::abs(x);
        if (width <= 0) {
            return;
        }
        for (int y = output.first; y <= output.last_y; ++y) {
            std::memcpy(output.row(y) + first, from.row(y) + first - x,
                                  static_cast<std::size_t>(width) * sizeof(std::uint16_t));
        }
    };

    copy(root, root_x);
    canvas.fillRoundRect(panel_x, glass::First, PanelWidth, glass::Size, PanelRadius, _page_background_color);
    const int panel_right = panel_x + PanelWidth;
    if (push && panel_right <= glass::Last) {
        canvas.fillRect(panel_right, glass::First, glass::Last + 1 - panel_right, glass::Size, _page_background_color);
    }
    if (_page_surface == TransitionSurface::Snapshot) {
        copy(page, page_x);
    }
}

void PageTransition::copyCanvasTo(gfx::Canvas& snapshot)
{
    snapshot.copy(GetHAL().gfxCanvas());
}

}  // namespace settings::view
