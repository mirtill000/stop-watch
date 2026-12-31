/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// The pastel colors of the apps, made for a white display, turned into those for a black one: the background becomes
// black, that on this panel is off, the surfaces dark, the texts light, and the other colors keep their hue. No
// dependency on the hardware.
namespace dark_colors {

struct Parts {
    float hue        = 0.0F;
    float saturation = 0.0F;
    float lightness  = 0.0F;
    // The difference between the strongest and the weakest of the three.
    float chroma = 0.0F;
};

inline Parts split(std::uint32_t color)
{
    const float red   = static_cast<float>(color >> 16U & 0xFFU) / 255.0F;
    const float green = static_cast<float>(color >> 8U & 0xFFU) / 255.0F;
    const float blue  = static_cast<float>(color & 0xFFU) / 255.0F;
    const float high  = std::max({red, green, blue});
    const float low   = std::min({red, green, blue});
    Parts parts;
    parts.chroma    = high - low;
    parts.lightness = (high + low) / 2.0F;
    if (parts.chroma <= 0.0F) {
        return parts;
    }
    parts.saturation = parts.chroma / std::max(0.001F, 1.0F - std::fabs(2.0F * parts.lightness - 1.0F));
    if (high == red) {
        parts.hue = (green - blue) / parts.chroma + (green < blue ? 6.0F : 0.0F);
    } else if (high == green) {
        parts.hue = (blue - red) / parts.chroma + 2.0F;
    } else {
        parts.hue = (red - green) / parts.chroma + 4.0F;
    }
    return parts;
}

inline std::uint32_t join(float hue, float saturation, float lightness)
{
    const float half = saturation * std::min(lightness, 1.0F - lightness);
    const auto part  = [&](float shift) {
        const float place = std::fmod(shift + hue * 2.0F, 12.0F);
        const float value = lightness - half * std::max(-1.0F, std::min({place - 3.0F, 9.0F - place, 1.0F}));
        return static_cast<std::uint32_t>(std::lround(std::clamp(value, 0.0F, 1.0F) * 255.0F));
    };
    return part(0.0F) << 16U | part(8.0F) << 8U | part(4.0F);
}

// How bright it is for the eye, from 0 to 1: blue and red are darker than they seem.
inline float brightness(std::uint32_t color)
{
    const auto part = [color](unsigned shift) {
        const float value = static_cast<float>(color >> shift & 0xFFU) / 255.0F;
        return value * value;
    };
    return part(16) * 0.2126F + part(8) * 0.7152F + part(0) * 0.0722F;
}

inline float contrast(std::uint32_t first, std::uint32_t second)
{
    const float one   = brightness(first) + 0.05F;
    const float other = brightness(second) + 0.05F;
    return std::max(one, other) / std::min(one, other);
}

// A text on a button may follow the same way as the button: then it takes the other end.
inline std::uint32_t readable(std::uint32_t text, std::uint32_t behind)
{
    constexpr float Enough = 3.0F;
    if (contrast(text, behind) >= Enough) {
        return text;
    }
    return contrast(0x0C0F16U, behind) > contrast(0xFFFFFFU, behind) ? 0x0C0F16U : 0xFFFFFFU;
}

// Pastel backgrounds are turned: what is already dark stays as it is.
inline bool isLight(std::uint32_t background)
{
    return split(background).lightness > 0.6F;
}

// The background is the color that fills the screen.
inline std::uint32_t onBlack(std::uint32_t color, std::uint32_t background)
{
    if (color == background) {
        return 0;
    }
    struct Step {
        float from;
        float to;
    };
    static constexpr std::array<Step, 8> Steps = {{{0.0F, 0.96F},
                                                   {0.25F, 0.90F},
                                                   {0.42F, 0.74F},
                                                   {0.60F, 0.63F},
                                                   {0.74F, 0.42F},
                                                   {0.84F, 0.22F},
                                                   {0.92F, 0.15F},
                                                   {1.0F, 0.13F}}};
    auto parts                                 = split(color);
    std::size_t before                         = 0;
    while (before + 2 < Steps.size() && parts.lightness > Steps[before + 1].from) {
        ++before;
    }
    const auto& low      = Steps[before];
    const auto& high     = Steps[before + 1];
    const float along    = (parts.lightness - low.from) / (high.from - low.from);
    const float light    = low.to + (high.to - low.to) * std::clamp(along, 0.0F, 1.0F);
    const bool colorless = parts.chroma < 0.02F;
    float saturation     = std::min(1.0F, parts.saturation * 1.15F);
    if (light < 0.3F) {
        // White surfaces take a little of the color of the app; none of them is garish.
        const auto ground = split(background);
        parts.hue         = colorless ? ground.hue : parts.hue;
        saturation        = colorless ? (ground.chroma < 0.02F ? 0.0F : 0.25F) : std::min(saturation, 0.45F);
    } else if (colorless) {
        saturation = 0.0F;
    }
    // What stands out must do so also when it is blue.
    constexpr float Weakest = 0.26F;
    const bool stands_out   = parts.lightness < 0.72F || (parts.chroma > 0.35F && parts.lightness < 0.82F);
    std::uint32_t result    = join(parts.hue, saturation, light);
    for (float more = light + 0.03F; stands_out && more < 0.95F && brightness(result) < Weakest; more += 0.03F) {
        result = join(parts.hue, saturation, more);
    }
    return result;
}

}  // namespace dark_colors
