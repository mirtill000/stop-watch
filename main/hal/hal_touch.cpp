/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"
#include "hal_internal.h"
#include "round_screen.h"
#include "touch_samples.h"

#include <M5IOE1.h>
#include <array>
#include <atomic>
#include <driver/gpio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <utility>

// The StopWatch has one of two touch chips, by its revision. A task of its own reads it, as often while a picture is
// drawn: the finger is followed better, and the pictures do not wait for it. Registers and times are those of the
// original firmware and of M5GFX.

namespace {

constexpr char Tag[]                  = "HAL-TOUCH";
constexpr std::uint8_t ResetPin       = M5IOE1_PIN_4;
constexpr gpio_num_t InterruptPin     = GPIO_NUM_13;
constexpr std::uint8_t Cst820Address  = 0x15;
constexpr std::uint8_t Cst9217Address = 0x5a;
constexpr int TimeoutMs               = 12;
constexpr std::uint32_t ResetMs       = 10;
constexpr std::uint32_t StartMs       = 50;
constexpr std::uint32_t PollMs        = 10;
// Without a finger, and without the signal of the chip.
constexpr std::uint32_t SlowPollMs = 30;
// The same, when the signal is known to work. Each reading keeps the bus for two milliseconds.
constexpr std::uint32_t RarePollMs = 200;
// A finger does not go away because of a lost message.
constexpr std::uint32_t LostMs = 80;

enum class Chip : std::uint8_t { None, Cst820, Cst9217 };
enum class Step : std::uint8_t { Off, Reset, Starting, Ready };

Chip chip                      = Chip::None;
Step step                      = Step::Off;
i2c_master_dev_handle_t device = nullptr;
std::uint32_t step_at          = 0;
std::uint32_t read_at          = 0;
std::uint32_t good_at          = 0;
bool touched                   = false;
int last_x                     = 0;
int last_y                     = 0;
// The signal of the chip is short: between two pictures it would be missed.
std::atomic<bool> signalled{false};
bool signal_works = false;

// The chip and everything above belong to who has the first one. It is free only when nothing is on the bus: after
// touchSetAsleep() the processor may sleep. The second one is for the readings alone.
SemaphoreHandle_t chip_lock = nullptr;
portMUX_TYPE samples_lock   = portMUX_INITIALIZER_UNLOCKED;
TouchSamples samples;
// Without it the chip is read between two pictures.
TaskHandle_t reader = nullptr;
std::atomic<bool> locked{false};
// After a pause somebody waits to know that there is no finger.
bool unknown = true;

void onSignal(void*)
{
    signalled = true;
    if (reader != nullptr) {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(reader, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

class ChipLock {
public:
    ChipLock()
    {
        xSemaphoreTake(chip_lock, portMAX_DELAY);
    }
    ~ChipLock()
    {
        xSemaphoreGive(chip_lock);
    }
    ChipLock(const ChipLock&)            = delete;
    ChipLock& operator=(const ChipLock&) = delete;
};

bool attach(std::uint8_t address)
{
    i2c_device_config_t config = {};
    config.dev_addr_length     = I2C_ADDR_BIT_LEN_7;
    config.device_address      = address;
    config.scl_speed_hz        = 100000;
    return i2c_master_bus_add_device(hal::internal::i2cBus(), &config, &device) == ESP_OK;
}

void detach()
{
    if (device != nullptr) {
        i2c_master_bus_rm_device(device);
        device = nullptr;
    }
}

template <std::size_t Size>
bool write(const std::array<std::uint8_t, Size>& data)
{
    return i2c_master_transmit(device, data.data(), data.size(), TimeoutMs) == ESP_OK;
}

template <std::size_t Size, std::size_t Length>
bool read(const std::array<std::uint8_t, Size>& address, std::array<std::uint8_t, Length>& data)
{
    return i2c_master_transmit_receive(device, address.data(), address.size(), data.data(), data.size(), TimeoutMs) ==
           ESP_OK;
}

// The commands of the CST9217.
constexpr std::array<std::uint8_t, 2> InfoMode   = {0xd1, 0x01};
constexpr std::array<std::uint8_t, 2> SleepMode  = {0xd1, 0x05};
constexpr std::array<std::uint8_t, 2> NormalMode = {0xd1, 0x09};

bool findCst820()
{
    std::array<std::uint8_t, 1> id{};
    return i2c_master_probe(hal::internal::i2cBus(), Cst820Address, TimeoutMs) == ESP_OK && attach(Cst820Address) &&
           read(std::array<std::uint8_t, 1>{0xa7}, id) && id[0] != 0;
}

bool findCst9217()
{
    if (i2c_master_probe(hal::internal::i2cBus(), Cst9217Address, TimeoutMs) != ESP_OK || !attach(Cst9217Address) ||
        !write(InfoMode)) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
    std::array<std::uint8_t, 4> data{};
    if (!read(std::array<std::uint8_t, 2>{0xd1, 0xfc}, data) || data[2] != 0xca || data[3] != 0xca ||
        !read(std::array<std::uint8_t, 2>{0xd2, 0x04}, data) || data[2] != 0x17 || data[3] != 0x92) {
        return false;
    }
    if (!write(NormalMode)) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
    return true;
}

// False when the chip did not answer. Otherwise the finger is in the three values above.
bool readCst820()
{
    std::array<std::uint8_t, 7> data{};
    if (!read(std::array<std::uint8_t, 1>{0x00}, data)) {
        return false;
    }
    touched = data[2] > 0;
    if (touched) {
        last_x = (data[3] & 0x0f) << 8 | data[4];
        last_y = (data[5] & 0x0f) << 8 | data[6];
    }
    return true;
}

bool readCst9217()
{
    constexpr std::uint8_t Marker = 0xab;
    std::array<std::uint8_t, 15> data{};
    if (!read(std::array<std::uint8_t, 2>{0xd0, 0x00}, data)) {
        return false;
    }
    if (data[6] != Marker || data[0] == Marker) {
        // Nothing new.
        return true;
    }
    if (!write(std::array<std::uint8_t, 3>{0xd0, 0x00, Marker})) {
        return false;
    }
    touched = (data[5] & 0x7f) > 0 && (data[0] & 0x0f) == 0x06;
    if (touched) {
        last_x = data[1] << 4 | data[3] >> 4;
        last_y = data[2] << 4 | (data[3] & 0x0f);
    }
    return true;
}

void sleepNow()
{
    if (chip == Chip::Cst820) {
        write(std::array<std::uint8_t, 2>{0xe5, 0x03});
    } else if (chip == Chip::Cst9217) {
        write(InfoMode);
        vTaskDelay(pdMS_TO_TICKS(10));
        write(SleepMode);
    }
}

// Goes on with the reset, that takes too long to wait for it.
void advance(std::uint32_t now)
{
    if (step == Step::Reset && now - step_at >= ResetMs) {
        hal::internal::ioeSetOutput(ResetPin, true);
        step    = Step::Starting;
        step_at = now;
    } else if (step == Step::Starting && now - step_at >= StartMs) {
        step    = Step::Ready;
        good_at = now;
        if (chip == Chip::Cst9217 && !write(NormalMode)) {
            ESP_LOGW(Tag, "the touch chip does not answer");
        }
    }
}

void addSample(bool finger, std::uint32_t now)
{
    const bool inside = last_x < round_screen::PanelSize && last_y < round_screen::PanelSize;
    portENTER_CRITICAL(&samples_lock);
    samples.add({finger && inside, last_x, last_y, now});
    portEXIT_CRITICAL(&samples_lock);
}

// Asks the chip, when it is time. Gives how long to wait before the next time, or nothing when there is nothing to do
// until somebody calls. With the lock.
TickType_t look(std::uint32_t now)
{
    if (step == Step::Off) {
        return portMAX_DELAY;
    }
    if (step != Step::Ready) {
        advance(now);
        return pdMS_TO_TICKS(PollMs);
    }
    if (locked) {
        // Only the buttons count.
        if (std::exchange(touched, false)) {
            addSample(false, now);
        }
        return portMAX_DELAY;
    }
    const std::uint32_t since = now - read_at;
    const std::uint32_t pause = signal_works && !unknown ? RarePollMs : SlowPollMs;
    if (since < PollMs) {
        return pdMS_TO_TICKS(PollMs - since);
    }
    if (!touched && !signalled && gpio_get_level(InterruptPin) != 0 && since < pause) {
        return pdMS_TO_TICKS(pause - since);
    }
    read_at              = now;
    const bool by_signal = signalled.exchange(false);
    const bool before    = touched;
    if (chip == Chip::Cst820 ? readCst820() : readCst9217()) {
        good_at = now;
        if (touched && !before) {
            // A finger that came without it: ask often again.
            signal_works = by_signal;
        }
        if (touched || before || unknown) {
            addSample(touched, now);
        }
        unknown = false;
    } else if (now - good_at >= LostMs && (touched || unknown)) {
        // A chip that rests does not answer: there is no finger.
        touched = false;
        unknown = false;
        addSample(false, now);
    }
    return pdMS_TO_TICKS(touched ? PollMs : (signal_works && !unknown ? RarePollMs : SlowPollMs));
}

void readerTask(void*)
{
    while (true) {
        TickType_t pause = 0;
        {
            const ChipLock lock;
            pause = look(GetHAL().millis());
        }
        ulTaskNotifyTake(pdTRUE, pause);
    }
}

void wakeReader()
{
    if (reader != nullptr) {
        xTaskNotifyGive(reader);
    }
}

// On the other core, that is free while this one draws.
void startReader()
{
    constexpr std::uint32_t StackBytes = 3072;
    if (xTaskCreatePinnedToCore(&readerTask, "touch", StackBytes, nullptr, uxTaskPriorityGet(nullptr) + 2, &reader,
                                1 - xPortGetCoreID()) != pdPASS) {
        reader = nullptr;
        ESP_LOGW(Tag, "the touch chip is read between two pictures");
    }
}

}  // namespace

namespace hal::internal {

esp_err_t touchInit()
{
    chip_lock = xSemaphoreCreateMutex();
    if (chip_lock == nullptr) {
        return ESP_ERR_NO_MEM;
    }
    gpio_config_t config = {};
    config.pin_bit_mask  = 1ULL << InterruptPin;
    config.mode          = GPIO_MODE_INPUT;
    config.pull_up_en    = GPIO_PULLUP_ENABLE;
    config.intr_type     = GPIO_INTR_NEGEDGE;
    if (const auto result = gpio_config(&config); result != ESP_OK) {
        return result;
    }
    // Without it the chip is only asked more often.
    if (const auto result = gpio_install_isr_service(0); result == ESP_OK || result == ESP_ERR_INVALID_STATE) {
        gpio_isr_handler_add(InterruptPin, &onSignal, nullptr);
    }
    for (int count = 0; count < 3; ++count) {
        ioeSetOutput(ResetPin, false);
        vTaskDelay(pdMS_TO_TICKS(ResetMs));
        ioeSetOutput(ResetPin, true);
        vTaskDelay(pdMS_TO_TICKS(StartMs));
        if (findCst820()) {
            chip = Chip::Cst820;
        } else {
            detach();
            if (findCst9217()) {
                chip = Chip::Cst9217;
            } else {
                detach();
            }
        }
        if (chip != Chip::None) {
            step = Step::Ready;
            ESP_LOGI(Tag, "%s", chip == Chip::Cst820 ? "CST820" : "CST9217");
            startReader();
            return ESP_OK;
        }
    }
    return ESP_ERR_NOT_FOUND;
}

void touchSetAsleep(bool asleep)
{
    if (chip == Chip::None) {
        return;
    }
    {
        // A reading that is going on ends first: then the bus is silent.
        const ChipLock lock;
        touched = false;
        portENTER_CRITICAL(&samples_lock);
        samples.clear();
        portEXIT_CRITICAL(&samples_lock);
        if (asleep) {
            if (step == Step::Ready) {
                sleepNow();
            } else {
                // It had just begun to wake.
                ioeSetOutput(ResetPin, true);
            }
            step = Step::Off;
            return;
        }
        // Only a reset wakes it.
        ioeSetOutput(ResetPin, false);
        step    = Step::Reset;
        step_at = GetHAL().millis();
        unknown = true;
    }
    wakeReader();
}

void touchSetLocked(bool lock)
{
    if (chip == Chip::None || locked == lock) {
        return;
    }
    {
        const ChipLock held;
        locked  = lock;
        unknown = true;
        good_at = GetHAL().millis();
    }
    wakeReader();
}

TouchSamples touchTake(std::uint32_t now)
{
    if (chip != Chip::None && reader == nullptr) {
        const ChipLock lock;
        look(now);
    }
    portENTER_CRITICAL(&samples_lock);
    const TouchSamples taken = samples;
    samples.clear();
    portEXIT_CRITICAL(&samples_lock);
    return taken;
}

}  // namespace hal::internal
