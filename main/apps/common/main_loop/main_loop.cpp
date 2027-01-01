/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "main_loop.h"

#include <apps/app_alarms/alarm_service.h>
#include <apps/app_pet/pet_steps.h>
#include <apps/common/ambient/ambient.h>
#include <apps/common/edge_light/edge_light.h>
#include <apps/common/look/look.h>
#include <apps/common/power_save/power_save.h>
#include <apps/common/screen_off/screen_off.h>
#include <apps/common/touch_guide/touch_guide.h>
#include <hal/hal.h>
#include <mooncake.h>

namespace main_loop {

void update()
{
    if (!alarms::service().update(GetHAL().millis()) && !touch_guide::update()) {
        mooncake::GetMooncake().update();
    }
    screen_off::update(GetHAL().millis());
    look::update(GetHAL().millis());
    edge_light::update(GetHAL().millis());
    ambient::update(GetHAL().millis());
    pet::updateSteps(GetHAL().millis());
    power_save::update(GetHAL().millis());
}

}  // namespace main_loop
