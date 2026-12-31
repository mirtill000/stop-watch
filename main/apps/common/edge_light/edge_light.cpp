/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "edge_light.h"

#include <algorithm>
#include <apps/app_alarms/alarm_service.h>
#include <apps/common/look/look.h>
#include <apps/common/screen_off/screen_off.h>
#include <cmath>
#include <hal/hal.h>
#include <optional>

namespace {

using round_screen::EdgeLight;

constexpr std::uint32_t FrameMs  = 40;
constexpr std::uint32_t VolumeMs = 1500;
constexpr std::uint32_t ChargeMs = 5000;
constexpr std::uint32_t PowerMs  = 500;
constexpr std::uint32_t RingMs   = 1200;

constexpr std::uint32_t VolumeColor = 0x3D9BFF;
constexpr std::uint32_t ChargeColor = 0x2BE070;
constexpr std::uint32_t TimerColor  = 0xFF8A1F;
constexpr std::uint32_t AlarmColor  = 0xFF3B4E;

struct Flash {
    std::uint32_t color   = 0;
    std::uint32_t length  = 0;
    std::uint32_t started = 0;
};

Flash flashing;
std::uint32_t updated_at = 0;
std::uint32_t power_at   = 0;
std::optional<int> volume;
std::uint32_t volume_at = 0;
bool volume_shown       = false;
std::optional<bool> powered;
std::uint32_t charge_at = 0;
bool charge_shown       = false;

// The strength goes from 0 to 1.
std::uint16_t color565(std::uint32_t color, float strength)
{
    const auto part = [&](unsigned shift) {
        return static_cast<std::uint32_t>(static_cast<float>(color >> shift & 0xFFU) *
                                          std::clamp(strength, 0.0F, 1.0F));
    };
    return static_cast<std::uint16_t>((part(16) >> 3U) << 11U | (part(8) >> 2U) << 5U | part(0) >> 3U);
}

EdgeLight ringOf(std::uint32_t color, float amount, float strength = 1.0F, float track = 0.18F)
{
    EdgeLight edge;
    edge.color  = color565(color, strength);
    edge.track  = color565(color, strength * track);
    edge.amount = std::clamp(static_cast<int>(std::lround(amount * EdgeLight::Whole)), 0, EdgeLight::Whole);
    return edge;
}

// From dark to light and back.
float pulse(std::uint32_t time, std::uint32_t length)
{
    return 0.5F - 0.5F * std::cos(static_cast<float>(time % length) / static_cast<float>(length) * 2.0F * 3.14159265F);
}

// Fades in the last part of its time.
float fading(std::uint32_t time, std::uint32_t length)
{
    constexpr float FadeMs = 300.0F;
    return std::min(1.0F, static_cast<float>(length - time) / FadeMs);
}

void readPower(std::uint32_t now)
{
    if (now - power_at < PowerMs) {
        return;
    }
    power_at            = now;
    const bool on_cable = GetHAL().getPowerSource() != PowerSource::Battery;
    if (powered && *powered != on_cable) {
        charge_at    = now;
        charge_shown = on_cable;
    }
    powered = on_cable;
}

void readVolume(std::uint32_t now)
{
    const int level = GetHAL().getSpeakerVolume();
    if (volume && *volume != level) {
        volume_at    = now;
        volume_shown = true;
    }
    volume = level;
}

EdgeLight timerRing(std::uint32_t now)
{
    float amount          = -1.0F;
    std::uint32_t soonest = 0;
    for (const auto& timer : alarms::service().timers().all()) {
        const std::uint32_t left = timer.countdown.remaining(now);
        if (timer.countdown.state() == alarms::Countdown::State::Running && (amount < 0.0F || left < soonest)) {
            soonest = left;
            amount = static_cast<float>(left) / static_cast<float>(std::max<std::uint32_t>(1, timer.countdown.total()));
        }
    }
    return amount < 0.0F ? EdgeLight{} : ringOf(TimerColor, amount, 0.85F);
}

EdgeLight choose(std::uint32_t now)
{
    if (alarms::service().ringing()) {
        return ringOf(AlarmColor, 1.0F, 0.15F + 0.85F * pulse(now, RingMs));
    }
    if (flashing.length > 0) {
        if (now - flashing.started < flashing.length) {
            return ringOf(flashing.color, 1.0F, pulse(now - flashing.started, flashing.length));
        }
        flashing = {};
    }
    if (volume_shown) {
        if (now - volume_at < VolumeMs) {
            return ringOf(VolumeColor, static_cast<float>(*volume) / 100.0F, fading(now - volume_at, VolumeMs));
        }
        volume_shown = false;
    }
    if (charge_shown) {
        if (now - charge_at < ChargeMs) {
            // It fills up to the level of the battery.
            const float level = static_cast<float>(std::clamp(GetHAL().getBatteryLevel(), 0, 100)) / 100.0F;
            const float grown = std::min(1.0F, static_cast<float>(now - charge_at) / 900.0F);
            return ringOf(ChargeColor, level * grown * (2.0F - grown), fading(now - charge_at, ChargeMs));
        }
        charge_shown = false;
    }
    // Not around a game: its picture goes up to the edge.
    return look::isCalm() ? timerRing(now) : EdgeLight{};
}

}  // namespace

namespace edge_light {

void flash(std::uint32_t color, std::uint32_t milliseconds)
{
    flashing = {color, milliseconds, GetHAL().millis()};
}

void update(std::uint32_t now)
{
    if (screen_off::isOff()) {
        return;
    }
    readPower(now);
    readVolume(now);
    if (now - updated_at < FrameMs) {
        return;
    }
    updated_at = now;
    GetHAL().setEdgeLight(look::hasEdge() ? choose(now) : round_screen::EdgeLight{});
}

}  // namespace edge_light
