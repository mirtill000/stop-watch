/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstdint>

// How the screens look on the display of the StopWatch: see docs/oled.md.
namespace look {

enum class Theme : std::uint8_t {
    // Black where there is nothing: those pixels are off.
    Black,
    // The colors of the original firmware.
    Pastel,
    Count,
};
inline constexpr const char* ThemeNames[] = {"Black", "Pastel"};

Theme theme();
bool setTheme(Theme theme);
bool isBlack();

// Texts, shapes and icons with all the pixels of the panel, or with fewer of them, as the games.
bool isSharp();
bool setSharp(bool sharp);

// The light on the edge of the glass: timer, charge, volume.
bool hasEdge();
bool setEdge(bool shown);

// Before a screen with menus and texts, or before a picture that moves quickly. The canvas may become black.
void useSharpCanvas(bool sharp);
// Whether the last one was a screen with menus and texts.
bool isCalm();
// The colors of an app, that were made for a light background. The dashboard, the menus and Settings have their own.
void useAppColors(bool app);

// Called by the main loop: moves the picture by a pixel each minute.
void update(std::uint32_t now);

}  // namespace look
