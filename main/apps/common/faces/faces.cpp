/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "faces.h"

#include <M5GFX.h>
#include <algorithm>
#include <apps/app_alarms/alarm_service.h>
#include <apps/app_pet/pet_clock.h>
#include <apps/common/gfx/canvas.h>
#include <apps/common/gfx/fill_polygon.h>
#include <apps/common/gfx/glass.h>
#include <apps/common/gfx/polygon.h>
#include <apps/common/gfx/ring.h>
#include <array>
#include <assets/assets.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {

using faces::Moment;

constexpr char SavedKey[] = "watch_face";
constexpr float Middle    = 120.0F;
constexpr int Center      = 120;

constexpr std::uint32_t White  = 0xFFFFFF;
constexpr std::uint32_t Soft   = 0x9AA6C0;
constexpr std::uint32_t Mark   = 0x4A5468;
constexpr std::uint32_t Orange = 0xFF8A1F;
constexpr std::uint32_t Blue   = 0x3D9BFF;
constexpr std::uint32_t Green  = 0x2BE070;
constexpr std::uint32_t Red    = 0xFF3B4E;
constexpr std::uint32_t Pink   = 0xFF4FA3;

constexpr std::array<const char*, 7> Weekdays = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
constexpr std::array<const char*, 12> Months  = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont TextFont{&font_noto_sans_semibold_20};
const lgfx::LVGLFont NumberFont{&font_noto_sans_semibold_32};
const lgfx::LVGLFont TimeFont{&font_noto_sans_semibold_64};
const lgfx::LVGLFont LargeFont{&font_noto_sans_semibold_116};
const lgfx::LVGLFont ThinFont{&font_noto_sans_extra_light_88};

void write(gfx::Canvas& canvas, const char* text, int x, int y, const lgfx::IFont& font, std::uint32_t color)
{
    canvas.setTextSize(1);
    canvas.setTextDatum(lgfx::textdatum_t::middle_center);
    canvas.setFont(&font);
    canvas.setTextColor(color);
    canvas.setBaseColor(std::uint32_t{0});
    canvas.drawString(text, x, y);
}

gfx::Point around(float turn, float radius)
{
    const float angle = turn * 2.0F * 3.14159265F;
    return {Middle + std::sin(angle) * radius, Middle - std::cos(angle) * radius};
}

// A straight bar between two distances from the middle, that may become narrower.
void drawBar(gfx::Canvas& canvas, float turn, float from, float to, float start, float end, std::uint32_t color)
{
    const auto near  = around(turn, from);
    const auto far   = around(turn, to);
    const auto aside = around(turn + 0.25F, 1.0F);
    const float x    = aside.x - Middle;
    const float y    = aside.y - Middle;
    gfx::Polygon bar;
    bar.add({near.x + x * start / 2.0F, near.y + y * start / 2.0F});
    bar.add({far.x + x * end / 2.0F, far.y + y * end / 2.0F});
    bar.add({far.x - x * end / 2.0F, far.y - y * end / 2.0F});
    bar.add({near.x - x * start / 2.0F, near.y - y * start / 2.0F});
    gfx::fillPolygon(canvas, bar, color);
}

std::string dateText(const Moment& moment)
{
    char text[24] = {};
    std::snprintf(text, sizeof(text), "%s %u %s", Weekdays[moment.time.weekday % 7U],
                  static_cast<unsigned>(moment.time.day), Months[(moment.time.month + 11U) % 12U]);
    return text;
}

std::string timeText(const Moment& moment)
{
    if (!moment.valid) {
        return "--:--";
    }
    char text[12] = {};
    const unsigned hour =
        moment.allDay ? moment.time.hour : (moment.time.hour % 12U == 0 ? 12U : moment.time.hour % 12U);
    std::snprintf(text, sizeof(text), moment.allDay ? "%02u:%02u" : "%u:%02u", hour,
                  static_cast<unsigned>(moment.time.minute));
    return text;
}

std::uint32_t batteryColor(const Moment& moment)
{
    return moment.battery <= 20 && !moment.charging ? Red : Green;
}

void drawAnalog(gfx::Canvas& canvas, const Moment& moment)
{
    constexpr float Edge = 163.0F;
    for (int minute = 0; minute < 60; ++minute) {
        const float turn = static_cast<float>(minute) / 60.0F;
        if (minute % 15 == 0) {
            continue;
        }
        if (minute % 5 == 0) {
            drawBar(canvas, turn, Edge - 22.0F, Edge, 5.0F, 5.0F, Soft);
        } else {
            drawBar(canvas, turn, Edge - 8.0F, Edge, 2.0F, 2.0F, Mark);
        }
    }
    const int side = 134;
    write(canvas, "12", Center, Center - side, NumberFont, White);
    write(canvas, "3", Center + side + 8, Center, NumberFont, White);
    write(canvas, "6", Center, Center + side, NumberFont, White);
    write(canvas, "9", Center - side - 8, Center, NumberFont, White);
    if (!moment.valid) {
        write(canvas, "Set the clock", Center, 170, SmallFont, Soft);
        return;
    }
    write(canvas, dateText(moment).c_str(), Center, 172, TextFont, Soft);
    if (!moment.alarm.empty()) {
        write(canvas, ("Alarm " + moment.alarm).c_str(), Center, 194, SmallFont, Pink);
    }
    if (moment.battery <= 20 || moment.charging) {
        write(canvas, (std::to_string(moment.battery) + "%").c_str(), Center, 66, SmallFont, batteryColor(moment));
    }
    const float seconds = static_cast<float>(moment.time.second) / 60.0F;
    const float minutes = (static_cast<float>(moment.time.minute) + seconds) / 60.0F;
    const float hours   = (static_cast<float>(moment.time.hour % 12) + minutes) / 12.0F;
    // With a dark border, to stay apart from what is under them.
    drawBar(canvas, hours, 14.0F, 88.0F, 15.0F, 12.0F, 0x000000U);
    drawBar(canvas, hours, 0.0F, 85.0F, 10.0F, 7.0F, White);
    drawBar(canvas, minutes, 14.0F, 135.0F, 12.0F, 9.0F, 0x000000U);
    drawBar(canvas, minutes, 0.0F, 132.0F, 7.0F, 4.0F, White);
    drawBar(canvas, seconds, -26.0F, 146.0F, 2.6F, 1.6F, Orange);
    canvas.fillSmoothCircle(Center, Center, 7, Orange);
    canvas.fillSmoothCircle(Center, Center, 2, std::uint32_t{0});
}

void drawDigital(gfx::Canvas& canvas, const Moment& moment)
{
    // The seconds go around the glass.
    for (int second = 0; second < 60; ++second) {
        const bool past  = moment.valid && second <= moment.time.second;
        const float turn = static_cast<float>(second) / 60.0F;
        drawBar(canvas, turn, second % 5 == 0 ? 152.0F : 156.0F, 163.0F, 3.0F, 3.0F, past ? Blue : 0x1C2434U);
    }
    write(canvas, timeText(moment).c_str(), Center, Center, LargeFont, White);
    if (moment.valid) {
        write(canvas, dateText(moment).c_str(), Center, 40, NumberFont, Blue);
        if (!moment.allDay) {
            write(canvas, moment.time.hour < 12 ? "AM" : "PM", Center, 14, TextFont, Soft);
        }
    } else {
        write(canvas, "Set the clock", Center, 40, TextFont, Soft);
    }
    const std::string battery = std::to_string(moment.battery) + "%";
    const std::string& other  = moment.timer ? moment.timerLeft : moment.alarm;
    if (other.empty()) {
        write(canvas, battery.c_str(), Center, 200, TextFont, batteryColor(moment));
    } else {
        write(canvas, battery.c_str(), Center - 42, 200, TextFont, batteryColor(moment));
        write(canvas, other.c_str(), Center + 42, 200, TextFont, moment.timer ? Orange : Pink);
    }
}

void drawRings(gfx::Canvas& canvas, const Moment& moment)
{
    struct Part {
        float amount;
        std::uint32_t color;
        std::uint32_t track;
        bool shown;
    };
    const float hours =
        (static_cast<float>(moment.time.hour % 12) + static_cast<float>(moment.time.minute) / 60.0F) / 12.0F;
    // As the alarm gets nearer its ring fills up, during the last twelve hours.
    const float alarm = moment.alarmIn ? 1.0F - static_cast<float>(std::min(*moment.alarmIn, 720)) / 720.0F : 0.0F;
    const std::array<Part, 4> parts = {{
        {moment.valid ? std::max(hours, 0.004F) : 0.0F, Blue, 0x0B1D33U, true},
        {static_cast<float>(moment.battery) / 100.0F, batteryColor(moment), 0x08291AU, true},
        {std::max(alarm, 0.004F), Pink, 0x300E20U, moment.alarmIn.has_value()},
        {moment.timer.value_or(0.0F), Orange, 0x30190AU, moment.timer.has_value()},
    }};
    float radius                    = 158.0F;
    for (const auto& part : parts) {
        if (part.shown) {
            const gfx::Ring ring{Middle, Middle, radius, 11.0F};
            gfx::drawRing(canvas, ring, 1.0F, part.track);
            gfx::drawRing(canvas, ring, part.amount, part.color);
        }
        radius -= 15.0F;
    }
    write(canvas, timeText(moment).c_str(), Center, Center - 2, TimeFont, White);
    write(canvas, moment.valid ? dateText(moment).c_str() : "Set the clock", Center, 74, TextFont, Blue);
    write(canvas, (std::to_string(moment.battery) + "%").c_str(), Center, 164, TextFont, batteryColor(moment));
    const bool timer = moment.timer.has_value();
    write(canvas, timer ? moment.timerLeft.c_str() : moment.alarm.c_str(), Center, 186, TextFont,
          timer ? Orange : Pink);
}

// Black on white, with the red hand that goes around in 58.5 seconds and waits for the minute: only then the minute
// hand moves, all at once.
void drawStation(gfx::Canvas& canvas, const Moment& moment)
{
    constexpr std::uint32_t Dial   = 0xF6F6F2;
    constexpr std::uint32_t Ink    = 0x101010;
    constexpr std::uint32_t Signal = 0xE3051B;
    // Everything is a part of the glass.
    constexpr float Unit         = 1.66F;
    constexpr float RoundSeconds = 58.5F;

    canvas.fillRect(glass::First, glass::First, glass::Size, glass::Size, Dial);
    for (int minute = 0; minute < 60; ++minute) {
        const float turn = static_cast<float>(minute) / 60.0F;
        if (minute % 5 == 0) {
            drawBar(canvas, turn, 73.0F * Unit, 97.0F * Unit, 7.0F * Unit, 7.0F * Unit, Ink);
        } else {
            drawBar(canvas, turn, 90.0F * Unit, 97.0F * Unit, 2.8F * Unit, 2.8F * Unit, Ink);
        }
    }
    if (!moment.valid) {
        canvas.setTextColor(Ink);
        canvas.setBaseColor(Dial);
        canvas.setTextSize(1);
        canvas.setTextDatum(lgfx::textdatum_t::middle_center);
        canvas.setFont(&TextFont);
        canvas.drawString("Set the clock", Center, Center);
        return;
    }
    const float seconds = static_cast<float>(moment.time.second) + static_cast<float>(moment.millisecond) / 1000.0F;
    const float minutes = static_cast<float>(moment.time.minute) / 60.0F;
    const float hours   = (static_cast<float>(moment.time.hour % 12) + minutes) / 12.0F;
    const float round   = std::min(seconds / RoundSeconds, 1.0F);
    drawBar(canvas, hours, -24.0F * Unit, 64.0F * Unit, 12.8F * Unit, 10.4F * Unit, Ink);
    drawBar(canvas, minutes, -24.0F * Unit, 92.0F * Unit, 10.4F * Unit, 7.2F * Unit, Ink);
    const auto disc = around(round, 62.4F * Unit);
    drawBar(canvas, round, -33.0F * Unit, 62.4F * Unit, 2.8F * Unit, 2.8F * Unit, Signal);
    // As a polygon, or it would jump from a pixel to the next one.
    constexpr int Corners  = gfx::Polygon::Capacity < 24 ? gfx::Polygon::Capacity : 24;
    constexpr float Radius = 10.5F * Unit;
    gfx::Polygon shape;
    for (int corner = 0; corner < Corners; ++corner) {
        const float angle = static_cast<float>(corner) / Corners * 2.0F * 3.14159265F;
        shape.add({disc.x + std::cos(angle) * Radius, disc.y + std::sin(angle) * Radius});
    }
    gfx::fillPolygon(canvas, shape, Signal);
    canvas.fillSmoothCircle(Center, Center, 4, Signal);
}

}  // namespace

namespace faces {

Moment now(std::uint32_t milliseconds)
{
    auto& hal = GetHAL();
    Moment moment;
    moment.valid    = hal.getDateTime(moment.time);
    static int last_second         = -1;
    static std::uint32_t second_at = 0;
    if (moment.time.second != last_second) {
        last_second = moment.time.second;
        second_at   = milliseconds;
    }
    moment.millisecond = static_cast<int>(std::min<std::uint32_t>(milliseconds - second_at, 999U));
    moment.allDay   = hal.deviceSettings().use24HourClock;
    moment.battery  = std::clamp(hal.getBatteryLevel(), 0, 100);
    moment.charging = hal.isBatteryCharging();
    if (const std::int64_t seconds = pet::secondsNow(-1); seconds >= 0) {
        for (const auto& alarm : alarms::service().saved().alarms) {
            const auto left = alarms::minutesToRing(alarm, seconds / 60);
            if (left && (!moment.alarmIn || *left < *moment.alarmIn)) {
                moment.alarmIn = left;
                moment.alarm   = alarms::timeText(alarm.hour, alarm.minute);
            }
        }
    }
    std::uint32_t soonest = 0;
    for (const auto& timer : alarms::service().timers().all()) {
        const std::uint32_t left  = timer.countdown.remaining(milliseconds);
        const std::uint32_t total = std::max<std::uint32_t>(1, timer.countdown.total());
        if (timer.countdown.state() == alarms::Countdown::State::Running && (!moment.timer || left < soonest)) {
            soonest      = left;
            moment.timer = std::min(1.0F, static_cast<float>(left) / static_cast<float>(total));
        }
    }
    if (moment.timer) {
        const unsigned seconds = (soonest + 999U) / 1000U;
        char text[16]          = {};
        if (seconds >= 3600U) {
            std::snprintf(text, sizeof(text), "%u:%02u:%02u", seconds / 3600U, seconds / 60U % 60U, seconds % 60U);
        } else {
            std::snprintf(text, sizeof(text), "%u:%02u", seconds / 60U, seconds % 60U);
        }
        moment.timerLeft = text;
    }
    return moment;
}

void draw(gfx::Canvas& canvas, Face face, const Moment& moment)
{
    canvas.fillScreen(std::uint32_t{0});
    switch (face) {
        case Face::Digital:
            drawDigital(canvas, moment);
            break;
        case Face::Station:
            drawStation(canvas, moment);
            break;
        case Face::Rings:
            drawRings(canvas, moment);
            break;
        default:
            drawAnalog(canvas, moment);
            break;
    }
}

void drawThin(gfx::Canvas& canvas, const Moment& moment)
{
    // Of a clock without a time the panel shows nothing at all.
    canvas.fillScreen(std::uint32_t{0});
    if (!moment.valid) {
        return;
    }
    // It goes around slowly: in a quarter of an hour no pixel is used twice.
    constexpr int Step = 9;
    const int minute   = moment.time.minute;
    const int up       = (minute * 7 % 15 - 7) * Step;
    const int aside    = (minute * 4 % 7 - 3) * 6;
    write(canvas, timeText(moment).c_str(), Center + aside, Center + up, ThinFont, 0xB8C4DCU);
}

Face chosen()
{
    const int saved = std::atoi(GetHAL().loadAppText(SavedKey).c_str());
    return static_cast<Face>(std::clamp(saved, 0, static_cast<int>(Face::Count) - 1));
}

bool choose(Face face)
{
    return GetHAL().saveAppText(SavedKey, std::to_string(static_cast<int>(face)));
}

}  // namespace faces
