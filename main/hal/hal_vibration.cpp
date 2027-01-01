/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"

#include "hal_internal.h"

#include <M5IOE1.h>
#include <algorithm>
#include <atomic>
#include <esp_log.h>
#include <esp_timer.h>

namespace {

constexpr char Tag[]              = "HAL-MOTOR";
constexpr std::uint8_t MotorPin   = M5IOE1_PIN_9;
constexpr std::uint8_t MotorPwm   = M5IOE1_PWM_CH1;
constexpr std::uint8_t Strength   = 80;
constexpr std::uint32_t LongestMs = 2000;
constexpr int Tries               = 3;

esp_timer_handle_t stop_timer = nullptr;
std::atomic<bool> turning{false};

// Not in the main loop: that can be busy, and the motor would go on.
void stop(void*)
{
    for (int count = 0; count < Tries; ++count) {
        if (hal::internal::ioeSetPwmQuick(MotorPwm, 0)) {
            turning = false;
            return;
        }
    }
    ESP_LOGW(Tag, "the motor does not stop");
    esp_timer_start_once(stop_timer, 100 * 1000);
}

}  // namespace

namespace hal::internal {

esp_err_t vibrationInit()
{
    // What the pin gives without PWM.
    if (!ioeSetOutput(MotorPin, false) || !ioeSetPwm(MotorPwm, 0)) {
        return ESP_FAIL;
    }
    const esp_timer_create_args_t arguments = {.callback              = stop,
                                               .arg                   = nullptr,
                                               .dispatch_method       = ESP_TIMER_TASK,
                                               .name                  = "motor",
                                               .skip_unhandled_events = true};
    return esp_timer_create(&arguments, &stop_timer);
}

bool vibrationIsOn()
{
    return turning;
}

}  // namespace hal::internal

bool Hal::vibrate(std::uint32_t ms)
{
    if (stop_timer == nullptr || ms == 0) {
        return false;
    }
    esp_timer_stop(stop_timer);
    turning = true;
    // Twice at most: a game goes on in the meantime.
    if (!hal::internal::ioeSetPwmQuick(MotorPwm, Strength) && !hal::internal::ioeSetPwmQuick(MotorPwm, Strength)) {
        stop(nullptr);
        return false;
    }
    return esp_timer_start_once(stop_timer, std::min(ms, LongestMs) * 1000ULL) == ESP_OK;
}
