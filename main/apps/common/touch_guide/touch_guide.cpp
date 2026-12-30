/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "touch_guide.h"

#include <M5GFX.h>
#include <apps/common/audio/audio.h>
#include <apps/common/screen_off/screen_off.h>
#include <assets/assets.h>
#include <cstring>
#include <hal/hal.h>
#include <memory>

namespace {

constexpr char SeenKey[]           = "touch_guide";
constexpr std::uint32_t Background = 0xCBDEEE;
constexpr std::uint32_t Tile       = 0xF4F4F5;
constexpr std::uint32_t Bar        = 0x6C7FA2;
constexpr std::uint32_t Text       = 0x3E4A63;
constexpr std::uint32_t Yellow     = 0xFFD75E;
constexpr std::uint32_t Blue       = 0x7FB2F0;

const lgfx::LVGLFont SmallFont{&font_noto_sans_semibold_16};
const lgfx::LVGLFont TitleFont{&font_noto_sans_semibold_20};

bool showing   = false;
bool drawn     = false;
bool was_armed = false;
// What the app had drawn: it may not draw again by itself.
std::unique_ptr<lgfx::LGFX_Sprite> behind;

void write(lgfx::LGFX_Sprite& canvas, const char* text, int x, int y, const lgfx::IFont& font, std::uint32_t color,
           std::uint32_t background)
{
    canvas.setFont(&font);
    canvas.setTextColor(color);
    canvas.setBaseColor(background);
    canvas.drawString(text, x, y);
}

void draw(lgfx::LGFX_Sprite& canvas)
{
    canvas.fillScreen(Background);
    canvas.setTextSize(1);
    canvas.setTextDatum(lgfx::textdatum_t::middle_center);
    write(canvas, "Touch here for", 120, 24, TitleFont, Text, Background);
    struct Zone {
        const char* name;
        int x;
        int width;
        std::uint32_t mark;
        const char* button;
    };
    // The parts of the glass, as in TouchKeys.
    for (const Zone& zone :
         {Zone{"PREV", 6, 70, Yellow, "yellow"}, Zone{"OK", 82, 76, 0, ""}, Zone{"NEXT", 164, 70, Blue, "blue"}}) {
        const int middle = zone.x + zone.width / 2;
        canvas.fillSmoothRoundRect(zone.x, 48, zone.width, 96, 18, Tile);
        write(canvas, zone.name, middle, zone.mark != 0 ? 78 : 96, TitleFont, Text, Tile);
        if (zone.mark != 0) {
            canvas.fillSmoothCircle(middle, 104, 8, zone.mark);
            write(canvas, zone.button, middle, 126, SmallFont, Bar, Tile);
        }
    }
    write(canvas, "Swipe to turn the pages", 120, 164, SmallFont, Text, Background);
    write(canvas, "Power button: Home", 120, 186, SmallFont, Text, Background);
    canvas.fillSmoothRoundRect(62, 202, 116, 30, 15, Bar);
    write(canvas, "OK to start", 120, 217, SmallFont, 0xFFFFFF, Bar);
}

void copy(const lgfx::LGFX_Sprite& from, lgfx::LGFX_Sprite& to)
{
    std::memcpy(to.getBuffer(), from.getBuffer(), from.bufferLength());
}

}  // namespace

namespace touch_guide {

void showOnce()
{
    if (GetHAL().loadAppText(SeenKey).empty()) {
        show();
    }
}

void show()
{
    showing   = true;
    drawn     = false;
    was_armed = false;
}

bool update()
{
    if (!showing) {
        return false;
    }
    auto& hal    = GetHAL();
    auto& canvas = hal.gfxCanvas();
    if (!drawn) {
        drawn  = true;
        behind = std::make_unique<lgfx::LGFX_Sprite>();
        behind->setPsram(true);
        behind->setColorDepth(canvas.getColorDepth());
        behind->setMargin(canvas.margin());
        if (behind->createSprite(canvas.width(), canvas.height()) == nullptr) {
            behind.reset();
        } else {
            copy(canvas, *behind);
        }
        draw(canvas);
        hal.presentGfx();
    }
    hal.updateButtonStates();
    screen_off::stayReadable();
    // The press that asked for this page does not close it.
    if (!was_armed) {
        was_armed = !hal.anyButtonDown();
        return true;
    }
    if (!hal.btnA.wasReleased() && !hal.btnPwr.wasReleased()) {
        return true;
    }
    audio::play_ui_sfx(audio::UiSfx::Confirm);
    hal.saveAppText(SeenKey, "seen");
    showing = false;
    if (behind != nullptr) {
        copy(*behind, canvas);
        behind.reset();
        hal.presentGfx();
    }
    // The apps must not see the end of this press.
    screen_off::waitForRelease();
    return true;
}

}  // namespace touch_guide
