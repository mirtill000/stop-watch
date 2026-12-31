/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "look.h"

#include "pixel_shift.h"

#include <M5GFX.h>
#include <apps/common/gfx/canvas.h>
#include <hal/hal.h>
#include <optional>
#include <string>

namespace {

// A choice kept as a text: empty is the first one, so that nothing is saved until somebody changes it.
class Choice {
public:
    Choice(const char* key, const char* other) : _key(key), _other(other)
    {
    }

    bool isOther()
    {
        if (!_value) {
            _value = GetHAL().loadAppText(_key) == _other;
        }
        return *_value;
    }
    bool set(bool other)
    {
        if (!GetHAL().saveAppText(_key, other ? _other : "")) {
            return false;
        }
        _value = other;
        return true;
    }

private:
    const char* const _key;
    const char* const _other;
    std::optional<bool> _value;
};

Choice pastel("look_theme", "pastel");
Choice soft("look_sharp", "off");
Choice no_edge("look_edge", "off");

bool calm = true;

}  // namespace

namespace look {

Theme theme()
{
    return pastel.isOther() ? Theme::Pastel : Theme::Black;
}

bool setTheme(Theme theme)
{
    return pastel.set(theme == Theme::Pastel);
}

bool isBlack()
{
    return theme() == Theme::Black;
}

bool isSharp()
{
    return !soft.isOther();
}

bool setSharp(bool sharp)
{
    return soft.set(!sharp);
}

bool hasEdge()
{
    return !no_edge.isOther();
}

bool setEdge(bool shown)
{
    return no_edge.set(!shown);
}

void useSharpCanvas(bool sharp)
{
    calm = sharp;
    GetHAL().setCanvasDense(sharp && isSharp());
}

bool isCalm()
{
    return calm;
}

void update(std::uint32_t now)
{
    constexpr std::uint32_t MinuteMs = 60 * 1000;
    const auto shift                 = pixel_shift::at(now / MinuteMs);
    GetHAL().gfxCanvas().setShift(shift.x, shift.y);
}

void useAppColors(bool app)
{
    GetHAL().gfxCanvas().setOnBlack(app && isBlack());
}

}  // namespace look
