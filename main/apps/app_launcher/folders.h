/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <mooncake.h>
#include <optional>
#include <vector>

namespace launcher {

enum class Folder : std::uint8_t {
    // Chosen in Settings among the apps of the others.
    Favorites,
    Daily,
    Control,
    Lab,
    Tools,
    Games,
    // Inside Games.
    Motion,
    Flying,
    Classics,
    // Games that need another device.
    Duo,
    // Not a folder of the menu: its apps are opened from the pages of Settings.
    Settings,
};

inline constexpr std::size_t FolderCount = 10;

// Install an app that is listed in a folder instead of the main carousel.
void installInFolder(Folder folder, std::unique_ptr<mooncake::AppAbility> app);

// Empty for apps listed in the main carousel.
std::optional<Folder> folderOf(int appId);

// They draw all the time: with fewer pixels they are quick, and they keep their colors with any theme.
bool isGame(int appId);

// The color that covers the screen between the menu and this app or folder: its own one, or the black of the theme.
std::uint32_t coverColor(int appId, std::uint32_t own);

// Empty for the folders of the main carousel.
std::optional<Folder> parentOf(Folder folder);
const char* folderName(Folder folder);

// Launcher items for the folders inside another one, or in the main carousel. Their IDs are negative and never match an
// app.
std::vector<mooncake::AppProps_t> folderItems(std::optional<Folder> parent);
std::optional<Folder> folderFromItemId(int itemId);
std::uint32_t folderColor(Folder folder);

}  // namespace launcher
