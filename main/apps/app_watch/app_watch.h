/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <apps/common/faces/faces.h>
#include <apps/common/key_manager/key_manager.h>
#include <cstdint>
#include <mooncake.h>

// The time on the whole glass: PREV and NEXT change the face, that is also the one of the Watch screensaver.
class AppWatch : public mooncake::AppAbility {
public:
    AppWatch();

    void onCreate() override;
    void onOpen() override;
    void onRunning() override;
    void onClose() override;

private:
    void step(int direction);

    std::uint32_t _theme_color;
    input::KeyManager _key_manager;
    faces::Face _face = faces::Face::Analog;
    int _drawn_second = -1;
    std::uint32_t _drawn_at = 0;
    bool _dirty       = true;
};
