/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal_internal.h"

#include <M5PM1.h>
#include <esp_log.h>
#include <esp_timer.h>

namespace {

constexpr char Tag[]           = "HAL-LED";
constexpr int Tries            = 3;
constexpr std::int64_t CheckUs = 2500 * 1000;

// In standby.
bool dark               = false;
std::int64_t checked_at = 0;

// The green one of the power chip. The bus can lose a message: what the chip answers is what counts.
bool setStatusLed(bool on)
{
    auto* power = hal::internal::pmic();
    for (int count = 0; power != nullptr && count < Tries; ++count) {
        std::uint8_t config = 0;
        if (power->setLedEnLevel(on) == M5PM1_OK && power->getPowerConfig(&config) == M5PM1_OK &&
            ((config & M5PM1_PWR_CFG_LED_CTRL) != 0) == on) {
            return true;
        }
    }
    return false;
}

}  // namespace

namespace hal::internal {

void ledsSetDark(bool is_dark)
{
    dark       = is_dark;
    checked_at = esp_timer_get_time();
    if (!setStatusLed(!dark)) {
        ESP_LOGW(Tag, "the LED did not change");
    }
}

void ledsCheck()
{
    if (!dark || esp_timer_get_time() - checked_at < CheckUs) {
        return;
    }
    checked_at          = esp_timer_get_time();
    auto* power         = pmic();
    std::uint8_t config = 0;
    if (power == nullptr || power->getPowerConfig(&config) != M5PM1_OK || (config & M5PM1_PWR_CFG_LED_CTRL) != 0) {
        ESP_LOGW(Tag, "the status LED was on in standby");
        setStatusLed(false);
    }
}

}  // namespace hal::internal
