/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"

#include "battery_gauge.h"
#include "hal_internal.h"

#include <M5IOE1.h>
#include <M5PM1.h>
#include <algorithm>
#include <array>
#include <driver/gpio.h>
#include <esp_check.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mutex>
#include <utility>

namespace {

constexpr char Tag[]        = "HAL-PWR";
constexpr gpio_num_t I2cScl = GPIO_NUM_48;
constexpr gpio_num_t I2cSda = GPIO_NUM_47;
// The second one is that of a chip that was never set up.
constexpr std::uint8_t IoeAddresses[] = {0x4f, 0x6f};
// After a cold start the pin expander does not answer at once.
constexpr std::int64_t IoeStartUs = 2000 * 1000;
constexpr auto ChargeStatusPin    = M5PM1_GPIO_NUM_2;
// Low, the battery takes 425 mA. Otherwise 185 mA.
constexpr auto ChargeCurrentPin = M5PM1_GPIO_NUM_3;
// Low, the USB port talks to the processor.
constexpr std::uint8_t UsbSwitchPin = M5IOE1_PIN_1;
// Only the motor uses it.
constexpr std::uint16_t MotorPwmRateHz = 5000;
constexpr const char* IoeLogTags[]     = {
    "M5IOE1",     "M5IOE1_I2C", "M5IOE1_GPIO", "M5IOE1_ADC", "M5IOE1_PWM",
    "M5IOE1_LED", "M5IOE1_AMP", "M5IOE1_IRQ",  "M5IOE1_SYS",
};

i2c_master_bus_handle_t i2c_bus = nullptr;
M5PM1 pmic_device;
M5IOE1 ioe_device;
// The same two chips, for what is asked often or while a game goes on: the libraries wait 50 ms before they try a lost
// message again.
i2c_master_dev_handle_t quick_pmic = nullptr;
i2c_master_dev_handle_t quick_ioe  = nullptr;
// A reading of the touch chip, in the other core, takes two of them.
constexpr int QuickTimeoutMs = 5;
// Lost messages in a row: until then the last value stays.
constexpr int MaximumLost = 3;
std::uint8_t ioe_address  = 0;
bool pmic_ready = false;
bool ioe_ready  = false;
bool chips_idle = false;
std::mutex ioe_mutex;
// What the chip said before a deep rest.
PowerSource power_source   = PowerSource::Unknown;
std::uint16_t battery_volt = 0;
bool battery_charging      = false;
// The power chip forgets a press as soon as it has told it.
bool red_was_pressed = false;

// The first message only wakes them. The libraries would do it alone, but they count the time in ticks, that stop while
// the processor sleeps.
template <typename Chip>
void wakeChip(Chip& chip)
{
    if (chips_idle) {
        chip.sendWakeSignal();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

bool startIoe()
{
    const std::int64_t start = esp_timer_get_time();
    do {
        for (const auto address : IoeAddresses) {
            // Asked first: the library writes an error for each try.
            if (i2c_master_probe(i2c_bus, address, 20) == ESP_OK &&
                ioe_device.begin(i2c_bus, address, M5IOE1_I2C_FREQ_100K, M5IOE1_INT_MODE_DISABLED) == M5IOE1_OK) {
                ESP_LOGI(Tag, "M5IOE1 at 0x%02x after %d ms", static_cast<unsigned>(address),
                         static_cast<int>((esp_timer_get_time() - start) / 1000));
                ioe_address = address;
                return true;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    } while (esp_timer_get_time() - start < IoeStartUs);
    return false;
}

esp_err_t addQuick(std::uint8_t address, i2c_master_dev_handle_t& device)
{
    i2c_device_config_t config = {};
    config.dev_addr_length     = I2C_ADDR_BIT_LEN_7;
    config.device_address      = address;
    config.scl_speed_hz        = 100000;
    return i2c_master_bus_add_device(i2c_bus, &config, &device);
}

template <std::size_t Size>
bool quickRead(i2c_master_dev_handle_t device, std::uint8_t address, std::array<std::uint8_t, Size>& data)
{
    return device != nullptr &&
           i2c_master_transmit_receive(device, &address, 1, data.data(), data.size(), QuickTimeoutMs) == ESP_OK;
}

// Wakes the chip first, if it sleeps.
template <std::size_t Size>
bool pmicRead(std::uint8_t address, std::array<std::uint8_t, Size>& data)
{
    return hal::internal::pmic() != nullptr && quickRead(quick_pmic, address, data);
}

}  // namespace

namespace hal::internal {

esp_err_t powerInit()
{
    for (const char* tag : IoeLogTags) {
        esp_log_level_set(tag, ESP_LOG_NONE);
    }
    // A touch chip that rests does not answer, many times in a second. Who uses the bus tells what fails.
    esp_log_level_set("i2c.master", ESP_LOG_NONE);

    i2c_master_bus_config_t config      = {};
    config.clk_source                   = I2C_CLK_SRC_DEFAULT;
    config.i2c_port                     = I2C_NUM_0;
    config.scl_io_num                   = I2cScl;
    config.sda_io_num                   = I2cSda;
    config.glitch_ignore_cnt            = 7;
    config.flags.enable_internal_pullup = true;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&config, &i2c_bus), Tag, "failed to initialize I2C bus");

    if (pmic_device.begin(i2c_bus, M5PM1_DEFAULT_ADDR, M5PM1_I2C_FREQ_100K) != M5PM1_OK) {
        ESP_LOGE(Tag, "M5PM1 initialization failed");
        return ESP_FAIL;
    }
    pmic_ready               = true;
    std::uint8_t wake_source = 0;
    if (pmic_device.getWakeSource(&wake_source, M5PM1_CLEAN_ONCE) == M5PM1_OK) {
        ESP_LOGI(Tag, "turned on by 0x%02x%s", static_cast<unsigned>(wake_source),
                 (wake_source & M5PM1_WAKE_SRC_TIM) != 0 ? ", the timer of an alarm" : "");
    }
    if (pmic_device.setI2cSleepTime(0) != M5PM1_OK || pmic_device.setChargeEnable(true) != M5PM1_OK ||
        pmic_device.setLedEnLevel(true) != M5PM1_OK || pmic_device.setBoostEnable(false) != M5PM1_OK ||
        pmic_device.setSingleResetDisable(true) != M5PM1_OK || pmic_device.setDoubleOffDisable(false) != M5PM1_OK ||
        pmic_device.wdtSet(0) != M5PM1_OK) {
        ESP_LOGE(Tag, "M5PM1 startup configuration failed");
        return ESP_FAIL;
    }

    // The clock has no battery of its own: it goes on with this when the device is off.
    if (pmic_device.ldoSetPowerHold(true) != M5PM1_OK) {
        ESP_LOGW(Tag, "the clock may stop when the device is off");
    }

    if (!startIoe()) {
        ESP_LOGE(Tag, "M5IOE1 initialization failed");
        return ESP_FAIL;
    }
    ioe_ready = true;
    ESP_RETURN_ON_ERROR(addQuick(M5PM1_DEFAULT_ADDR, quick_pmic), Tag, "no memory for the power chip");
    ESP_RETURN_ON_ERROR(addQuick(ioe_address, quick_ioe), Tag, "no memory for the pin expander");
    if (ioe_device.setI2cSleepTime(0) != M5IOE1_OK || ioe_device.setPwmFrequency(MotorPwmRateHz) != M5IOE1_OK) {
        ESP_LOGE(Tag, "M5IOE1 startup configuration failed");
        return ESP_FAIL;
    }

    if (pmic_device.gpioSetFunc(ChargeStatusPin, M5PM1_GPIO_FUNC_GPIO) != M5PM1_OK ||
        pmic_device.gpioSetMode(ChargeStatusPin, M5PM1_GPIO_MODE_INPUT) != M5PM1_OK ||
        pmic_device.gpioSetPull(ChargeStatusPin, M5PM1_GPIO_PULL_NONE) != M5PM1_OK ||
        pmic_device.gpioSet(ChargeCurrentPin, M5PM1_GPIO_MODE_OUTPUT, 0, M5PM1_GPIO_PULL_NONE,
                            M5PM1_GPIO_DRIVE_PUSHPULL) != M5PM1_OK ||
        !ioeSetOutput(UsbSwitchPin, false)) {
        ESP_LOGE(Tag, "power rail initialization failed");
        return ESP_FAIL;
    }

    ESP_LOGI(Tag, "power initialized, the port is off");
    return ESP_OK;
}

i2c_master_bus_handle_t i2cBus()
{
    return i2c_bus;
}

M5PM1* pmic()
{
    if (!pmic_ready) {
        return nullptr;
    }
    wakeChip(pmic_device);
    return &pmic_device;
}

bool readPowerButton(bool& down)
{
    std::array<std::uint8_t, 1> status{};
    if (!pmicRead(M5PM1_REG_BTN_STATUS, status)) {
        return false;
    }
    down            = (status[0] & 0x01U) != 0;
    red_was_pressed = red_was_pressed || (status[0] & 0x80U) != 0;
    return true;
}

bool takePowerButtonPress()
{
    bool down = false;
    if (!readPowerButton(down)) {
        readPowerButton(down);
    }
    return std::exchange(red_was_pressed, false);
}

M5IOE1* ioe()
{
    if (!ioe_ready) {
        return nullptr;
    }
    wakeChip(ioe_device);
    return &ioe_device;
}

bool ioeSetOutput(std::uint8_t pin, bool on)
{
    std::lock_guard<std::mutex> lock(ioe_mutex);
    auto* device = ioe();
    if (device == nullptr) {
        return false;
    }
    m5ioe1_err_t error = M5IOE1_OK;
    // The level first, or the pin would give the old one for a moment.
    device->digitalWriteWithRes(pin, on ? HIGH : LOW, &error);
    if (error != M5IOE1_OK || device->setDriveMode(pin, M5IOE1_DRIVE_PUSHPULL) != M5IOE1_OK) {
        return false;
    }
    device->pinModeWithRes(pin, OUTPUT, &error);
    if (error != M5IOE1_OK) {
        return false;
    }
    device->digitalWriteWithRes(pin, on ? HIGH : LOW, &error);
    return error == M5IOE1_OK;
}

bool ioeRelease(std::uint8_t pin)
{
    std::lock_guard<std::mutex> lock(ioe_mutex);
    auto* device       = ioe();
    m5ioe1_err_t error = M5IOE1_FAIL;
    if (device != nullptr) {
        device->pinModeWithRes(pin, INPUT, &error);
    }
    return error == M5IOE1_OK;
}

bool ioeReadOutput(std::uint8_t pin)
{
    std::lock_guard<std::mutex> lock(ioe_mutex);
    auto* device = ioe();
    if (device == nullptr) {
        return false;
    }
    m5ioe1_err_t error = M5IOE1_OK;
    return device->digitalReadWithRes(pin, &error) == HIGH && error == M5IOE1_OK;
}

bool ioeSetPwm(std::uint8_t channel, std::uint8_t percent)
{
    std::lock_guard<std::mutex> lock(ioe_mutex);
    auto* device = ioe();
    // Without PWM the pin stays low, and the pin expander can sleep.
    return device != nullptr && device->setPwmDuty(channel, percent, false, percent > 0) == M5IOE1_OK;
}

bool ioeSetPwmQuick(std::uint8_t channel, std::uint8_t percent)
{
    if (chips_idle) {
        return ioeSetPwm(channel, percent);
    }
    // As the library writes it. A message of its own, with a register that nobody else uses: no lock is needed.
    const auto address         = static_cast<std::uint8_t>(M5IOE1_REG_PWM1_DUTY_L + channel * 2);
    const unsigned duty        = percent * 0x0FFFU / 100U;
    const std::uint8_t low     = duty & 0xFFU;
    const std::uint8_t high    = (duty >> 8U) | (percent > 0 ? M5IOE1_PWM_ENABLE : 0U);
    const std::array data      = {address, low, high};
    std::array<std::uint8_t, 2> written{};
    return quick_ioe != nullptr &&
           i2c_master_transmit(quick_ioe, data.data(), data.size(), QuickTimeoutMs) == ESP_OK &&
           quickRead(quick_ioe, address, written) && written[0] == low && (written[1] & 0xCFU) == high;
}

bool chipsSetIdle(bool idle)
{
    auto* power    = pmic();
    auto* expander = ioe();
    if (power == nullptr || expander == nullptr) {
        return false;
    }
    const std::uint8_t seconds = idle ? 1 : 0;
    const bool power_done      = power->setI2cSleepTime(seconds) == M5PM1_OK;
    const bool expander_done   = expander->setI2cSleepTime(seconds) == M5IOE1_OK;
    chips_idle                 = idle;
    return power_done && expander_done;
}

void refreshPowerSource()
{
    static int lost = 0;
    std::array<std::uint8_t, 1> source{};
    if (!pmicRead(M5PM1_REG_PWR_SRC, source)) {
        if (++lost > MaximumLost) {
            power_source = PowerSource::Unknown;
        }
        return;
    }
    lost         = 0;
    power_source = PowerSource::Unknown;
    switch (static_cast<m5pm1_pwr_src_t>(source[0] & 0x07U)) {
        case M5PM1_PWR_SRC_BAT:
            power_source = PowerSource::Battery;
            break;
        case M5PM1_PWR_SRC_5VIN:
            power_source = PowerSource::TypeC;
            break;
        case M5PM1_PWR_SRC_5VINOUT:
            power_source = PowerSource::Chain;
            break;
        default:
            break;
    }
}

}  // namespace hal::internal

std::uint16_t Hal::getBatteryVoltage()
{
    if (hal::internal::isDeepResting()) {
        return battery_volt;
    }
    static int lost = 0;
    std::array<std::uint8_t, 2> millivolts{};
    if (pmicRead(M5PM1_REG_VBAT_L, millivolts)) {
        lost         = 0;
        battery_volt = static_cast<std::uint16_t>(millivolts[0] | millivolts[1] << 8U);
    } else if (++lost > MaximumLost) {
        battery_volt = 0;
    }
    return battery_volt;
}

int Hal::getBatteryLevel()
{
    static hal::BatteryGauge gauge;
    return gauge.update(getBatteryVoltage(), millis());
}

PowerSource Hal::getPowerSource()
{
    if (!hal::internal::isDeepResting()) {
        hal::internal::refreshPowerSource();
    }
    return power_source;
}

std::uint16_t Hal::getInputVoltage()
{
    auto* device = hal::internal::pmic();
    if (device == nullptr) {
        return 0;
    }

    std::uint16_t millivolts = 0;
    if (getPowerSource() == PowerSource::Chain) {
        return device->read5VInOut(&millivolts) == M5PM1_OK ? millivolts : 0;
    }
    return device->readVin(&millivolts) == M5PM1_OK ? millivolts : 0;
}

bool Hal::isBatteryCharging()
{
    static int lost = 0;
    std::array<std::uint8_t, 1> levels{};
    if (pmicRead(M5PM1_REG_GPIO_IN, levels)) {
        lost             = 0;
        battery_charging = (levels[0] >> ChargeStatusPin & 1U) == 0;
    } else if (++lost > MaximumLost) {
        battery_charging = false;
    }
    return battery_charging;
}

bool Hal::setBatteryChargingEnabled(bool enabled)
{
    auto* device = hal::internal::pmic();
    if (device == nullptr || device->setChargeEnable(enabled) != M5PM1_OK) {
        return false;
    }
    _battery_charging_enabled = enabled;
    return true;
}

bool Hal::isBatteryChargingEnabled()
{
    auto* device        = hal::internal::pmic();
    std::uint8_t config = 0;
    return device != nullptr && device->getPowerConfig(&config) == M5PM1_OK && (config & M5PM1_PWR_CFG_CHG_EN) != 0;
}

bool Hal::setPortPowerEnabled(bool enabled)
{
    auto* power = hal::internal::pmic();
    if (power == nullptr || power->setBoostEnable(enabled) != M5PM1_OK) {
        return false;
    }
    _port_power_enabled = enabled;
    return true;
}

bool Hal::setWakeTimer(std::uint32_t seconds)
{
    auto* device = hal::internal::pmic();
    if (device == nullptr) {
        return false;
    }
    return (seconds == 0 ? device->timerClear() : device->timerSet(seconds, M5PM1_TIM_ACTION_POWERON)) == M5PM1_OK;
}

bool Hal::setPowerButtonDoubleClickEnabled(bool enabled)
{
    if (_power_button_double_click_enabled == enabled) {
        return true;
    }

    auto* device = hal::internal::pmic();
    if (device == nullptr || device->setDoubleOffDisable(!enabled) != M5PM1_OK) {
        return false;
    }
    _power_button_double_click_enabled = enabled;
    return true;
}

// The infrared unit gets its 5 V from the port, unless the port is what powers the device.
bool Hal::setIrPowerEnabled(bool enabled)
{
    if (enabled == _ir_power_enabled) {
        return true;
    }
    if (!enabled) {
        _ir_power_enabled = false;
        return setPortPowerEnabled(false);
    }
    if (!isIrUnitEnabled() || (getPowerSource() != PowerSource::Chain && !setPortPowerEnabled(true))) {
        return false;
    }
    _ir_power_enabled = true;
    vTaskDelay(pdMS_TO_TICKS(20));
    return true;
}
