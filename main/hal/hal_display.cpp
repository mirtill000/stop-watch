/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "hal.h"

#include "hal_internal.h"
#include "round_screen.h"

#include <M5GFX.h>
#include <apps/common/splash/splash.h>
#include <assets/assets.h>
#include <M5IOE1.h>
#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <esp_err.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <lgfx/v1/panel/Panel_AMOLED.hpp>
#include <lvgl.h>
#include <sdkconfig.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <memory>
#include <new>

#if !CONFIG_COMPILER_OPTIMIZATION_SIZE || !CONFIG_PM_ENABLE || !CONFIG_ESP32S3_DATA_CACHE_64KB
#error \
    "sdkconfig.defaults has changed: delete sdkconfig.capitano (PlatformIO) or sdkconfig (idf.py), then build again. Your data on the device is not involved."
#endif

namespace {

constexpr char Tag[]                   = "HAL-DISP";
constexpr gpio_num_t LcdClockPin       = GPIO_NUM_40;
constexpr gpio_num_t LcdData0Pin       = GPIO_NUM_41;
constexpr gpio_num_t LcdData1Pin       = GPIO_NUM_42;
constexpr gpio_num_t LcdData2Pin       = GPIO_NUM_46;
constexpr gpio_num_t LcdData3Pin       = GPIO_NUM_45;
constexpr gpio_num_t LcdChipSelectPin  = GPIO_NUM_39;
constexpr std::uint8_t LcdResetPin     = M5IOE1_PIN_5;
constexpr std::uint8_t LcdPowerPin     = M5IOE1_PIN_8;
constexpr int LcdWriteFrequencyHz      = 80 * 1000 * 1000;
constexpr int CanvasSize               = round_screen::CanvasSize;
constexpr std::size_t FrameBufferBytes = round_screen::BufferPixels * sizeof(std::uint16_t);
constexpr std::size_t StripBytes       = round_screen::StripPixels * sizeof(std::uint16_t);
// From sleep to a steady picture, and between two changes.
constexpr std::uint32_t PanelSleepMs   = 120;
constexpr std::uint32_t PanelCommandMs = 5;
// The dimmest light that is still a light: zero is off.
constexpr int DimmestLevel = 6;

// The same commands as in the original firmware of the StopWatch, but dark until there is a picture.
class Co5300Panel final : public lgfx::Panel_AMOLED {
public:
    Co5300Panel()
    {
        _write_depth = lgfx::color_depth_t::rgb565_2Byte;
        _read_depth  = lgfx::color_depth_t::rgb565_2Byte;
    }

    const std::uint8_t* getInitCommands(std::uint8_t list_number) const override
    {
        static constexpr std::uint8_t InitCommands[] = {// Out of sleep.
                                                        0x11, 0 + CMD_INIT_DELAY, 150,
                                                        // Pictures through the four lines.
                                                        0xC4, 1, 0x80,
                                                        // The signal of each picture, on GPIO38.
                                                        0x35, 1, 0x80, 0x44, 2, 0x01, 0xD2,
                                                        // Light set by 0x51.
                                                        0x53, 1, 0x20, 0x20, 0, 0x36, 1, 0x00, 0x51, 1, 0x00, 0x29, 0,
                                                        0xFF, 0xFF};
        return list_number == 0 ? InitCommands : nullptr;
    }

    // Without the pause of the library: whoever wakes the panel waits for it.
    void sleep(bool asleep)
    {
        startWrite();
        write_cmd(asleep ? 0x10 : 0x11);
        _bus->wait();
        cs_control(true);
        endWrite();
    }
};

class StopWatchDisplay final : public lgfx::LGFX_Device {
public:
    void sleep(bool asleep)
    {
        _panel.sleep(asleep);
    }

    // The registers again, after the panel was without current. The bus is still there.
    void restart()
    {
        startWrite();
        _panel.command_list(_panel.getInitCommands(0));
        endWrite();
        setColorDepth(lgfx::color_depth_t::rgb565_2Byte);
        setRotation(0);
    }

    StopWatchDisplay()
    {
        auto bus_config        = _bus.config();
        bus_config.spi_host    = SPI2_HOST;
        bus_config.spi_mode    = 0;
        bus_config.freq_write  = LcdWriteFrequencyHz;
        bus_config.freq_read   = 1000 * 1000;
        bus_config.pin_sclk    = LcdClockPin;
        bus_config.pin_mosi    = GPIO_NUM_NC;
        bus_config.pin_miso    = GPIO_NUM_NC;
        bus_config.pin_dc      = GPIO_NUM_NC;
        bus_config.pin_io0     = LcdData0Pin;
        bus_config.pin_io1     = LcdData1Pin;
        bus_config.pin_io2     = LcdData2Pin;
        bus_config.pin_io3     = LcdData3Pin;
        bus_config.spi_3wire   = true;
        bus_config.dma_channel = SPI_DMA_CH_AUTO;
        // SPI2 is only for the display.
        bus_config.use_lock = false;
        _bus.config(bus_config);
        _panel.setBus(&_bus);

        auto panel_config            = _panel.config();
        panel_config.pin_cs          = LcdChipSelectPin;
        panel_config.pin_rst         = GPIO_NUM_NC;
        panel_config.pin_busy        = GPIO_NUM_NC;
        panel_config.memory_width    = 480;
        panel_config.memory_height   = 480;
        panel_config.panel_width     = round_screen::PanelSize;
        panel_config.panel_height    = round_screen::PanelSize;
        panel_config.offset_x        = 6;
        panel_config.offset_y        = 0;
        panel_config.offset_rotation = 0;
        panel_config.readable        = false;
        panel_config.invert          = false;
        panel_config.bus_shared      = false;
        _panel.config(panel_config);

        setPanel(&_panel);
    }

private:
    Co5300Panel _panel;
    lgfx::Bus_SPI _bus;
};

StopWatchDisplay LcdDisplay;
lgfx::LGFX_Sprite LcdCanvas{&LcdDisplay};
void* LcdFrameBuffer = nullptr;
// Two are filled while the two before them are sent.
constexpr int StripBuffers = 4;
std::array<std::uint16_t*, StripBuffers> LcdStrips{};
// One for each core.
std::array<std::unique_ptr<round_screen::Renderer>, 2> LcdRenderers;
bool panel_powered = true;

esp_err_t setDisplayDriveStrength()
{
    constexpr gpio_num_t DisplayPins[] = {LcdClockPin, LcdData0Pin, LcdData1Pin,
                                          LcdData2Pin, LcdData3Pin, LcdChipSelectPin};
    for (const auto pin : DisplayPins) {
        const auto error = gpio_set_drive_capability(pin, GPIO_DRIVE_CAP_3);
        if (error != ESP_OK) {
            return error;
        }
    }
    return ESP_OK;
}

// Half of the enlargement is done by the other core. It sleeps the rest of the time.
struct StripJob {
    int index             = 0;
    std::uint16_t* pixels = nullptr;
    round_screen::Strip strip;
};
StripJob strip_job;
TaskHandle_t strip_task       = nullptr;
SemaphoreHandle_t strip_ready = nullptr;

void stripTask(void*)
{
    while (true) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        strip_job.strip = LcdRenderers[1]->fill(strip_job.index, strip_job.pixels);
        xSemaphoreGive(strip_ready);
    }
}

// Without memory for it, this core does everything.
void startStripTask()
{
    constexpr std::uint32_t StackBytes = 3072;
    LcdRenderers[1].reset(new (std::nothrow) round_screen::Renderer(true));
    strip_ready = xSemaphoreCreateBinary();
    if (LcdRenderers[1] == nullptr || strip_ready == nullptr ||
        xTaskCreatePinnedToCore(&stripTask, "strips", StackBytes, nullptr, uxTaskPriorityGet(nullptr) + 1, &strip_task,
                                1 - xPortGetCoreID()) != pdPASS) {
        strip_task = nullptr;
        ESP_LOGW(Tag, "only one core for the display");
    }
}

// The canvas of the apps is in PSRAM: it would leave no internal memory to Wi-Fi and Bluetooth. The parts of the panel
// are sent by DMA from the internal one.
bool createCanvas()
{
    LcdFrameBuffer = heap_caps_aligned_alloc(CONFIG_LV_DRAW_BUF_ALIGN, FrameBufferBytes, MALLOC_CAP_SPIRAM);
    bool ready     = LcdFrameBuffer != nullptr;
    for (auto& strip : LcdStrips) {
        strip =
            static_cast<std::uint16_t*>(heap_caps_aligned_alloc(4, StripBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA));
        ready = ready && strip != nullptr;
    }
    LcdRenderers[0].reset(new (std::nothrow) round_screen::Renderer(true));
    if (!ready || LcdRenderers[0] == nullptr) {
        ESP_LOGE(Tag, "no memory for the display: %zu bytes of PSRAM, %zu internal", FrameBufferBytes,
                 StripBytes * StripBuffers);
        LcdRenderers[0].reset();
        return false;
    }
    startStripTask();
    LcdCanvas.setColorDepth(lgfx::color_depth_t::rgb565_2Byte);
    LcdCanvas.setMargin(round_screen::CanvasMargin);
    LcdCanvas.setBuffer(LcdFrameBuffer, CanvasSize, CanvasSize);
    LcdCanvas.fillScreen(TFT_BLACK);
    return true;
}

// It waits for the part before this one, so that its memory is free again.
void sendStrip(const round_screen::Strip& strip, const std::uint16_t* pixels)
{
    LcdDisplay.pushImageDMA(strip.x, strip.y, strip.width, strip.height,
                            reinterpret_cast<const lgfx::swap565_t*>(pixels));
}

void sendCanvas()
{
    const auto* buffer = static_cast<const std::uint16_t*>(LcdCanvas.getBuffer());
    const int rotation = GetHAL().getDisplayRotation();
    const bool shared  = strip_task != nullptr;
    LcdRenderers[0]->begin(buffer, rotation);
    if (shared) {
        LcdRenderers[1]->begin(buffer, rotation);
    }
    LcdDisplay.startWrite();
    for (int index = 0; index < round_screen::StripCount; index += 2) {
        auto* const first  = LcdStrips[static_cast<std::size_t>(index % StripBuffers)];
        auto* const second = LcdStrips[static_cast<std::size_t>(index % StripBuffers + 1)];
        const bool both    = index + 1 < round_screen::StripCount;
        if (both && shared) {
            strip_job.index  = index + 1;
            strip_job.pixels = second;
            xTaskNotifyGive(strip_task);
        }
        sendStrip(LcdRenderers[0]->fill(index, first), first);
        if (both) {
            if (shared) {
                xSemaphoreTake(strip_ready, portMAX_DELAY);
                sendStrip(strip_job.strip, second);
            } else {
                sendStrip(LcdRenderers[0]->fill(index + 1, second), second);
            }
        }
    }
    LcdDisplay.waitDMA();
    LcdDisplay.endWrite();
}

}  // namespace

namespace hal::internal {

// The panel has no light behind it: it is dark without current. The pin expander may have kept it on through a restart.
esp_err_t displayBlankBacklight()
{
    if (LcdRenderers[0] == nullptr) {
        gpio_reset_pin(LcdChipSelectPin);
        gpio_set_direction(LcdChipSelectPin, GPIO_MODE_OUTPUT);
        gpio_set_level(LcdChipSelectPin, 1);
        if (!ioeSetOutput(LcdPowerPin, false)) {
            ESP_LOGE(Tag, "failed to turn the panel off before its start");
            return ESP_FAIL;
        }
        return ESP_OK;
    }
    if (panel_powered) {
        LcdDisplay.setBrightness(0);
    }
    return ESP_OK;
}

static bool panelPowerOn()
{
    // The steps of the original firmware. The switch may not turn on at once: it is read again.
    ioeSetOutput(LcdResetPin, true);
    bool powered = false;
    for (int count = 0; !powered && count < 5; ++count) {
        ioeSetOutput(LcdPowerPin, true);
        vTaskDelay(pdMS_TO_TICKS(count == 0 ? 10 : 80));
        powered = ioeReadOutput(LcdPowerPin);
    }
    if (!powered) {
        ESP_LOGE(Tag, "failed to turn the panel on");
        return false;
    }
    if (!ioeSetOutput(LcdResetPin, false)) {
        ESP_LOGE(Tag, "failed to reset the panel");
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
    if (!ioeSetOutput(LcdResetPin, true)) {
        ESP_LOGE(Tag, "failed to release the reset of the panel");
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(10));
    return true;
}

bool displaySetPower(bool on)
{
    if (on == panel_powered) {
        return true;
    }
    if (!on) {
        // Low, or the pins would give current to a panel that has none.
        gpio_set_level(LcdChipSelectPin, 0);
        panel_powered = false;
        // As in the low consumption example of M5Stack, the pins are then left alone.
        return ioeSetOutput(LcdPowerPin, false) && ioeRelease(LcdPowerPin) && ioeRelease(LcdResetPin);
    }
    gpio_set_level(LcdChipSelectPin, 1);
    if (!panelPowerOn()) {
        return false;
    }
    LcdDisplay.restart();
    panel_powered = true;
    return true;
}

esp_err_t displayInit()
{
    if (!panelPowerOn()) {
        return ESP_FAIL;
    }
    if (!LcdDisplay.init_without_reset(false)) {
        ESP_LOGE(Tag, "failed to initialize the CO5300 through M5GFX");
        return ESP_FAIL;
    }
    if (const auto error = setDisplayDriveStrength(); error != ESP_OK) {
        ESP_LOGE(Tag, "failed to configure the pins of the display: %s", esp_err_to_name(error));
        return error;
    }
    LcdDisplay.setColorDepth(lgfx::color_depth_t::rgb565_2Byte);
    LcdDisplay.setSwapBytes(false);

    if (!createCanvas()) {
        return ESP_FAIL;
    }

    ESP_LOGI(Tag, "display initialized");
    return ESP_OK;
}

}  // namespace hal::internal

bool Hal::setDisplayRenderer(DisplayRenderer renderer)
{
    _display_renderer = renderer;
    return _display_initialized;
}

lgfx::LGFX_Sprite& Hal::gfxCanvas()
{
    assert(_display_initialized && _display_renderer == DisplayRenderer::Gfx);
    return LcdCanvas;
}

void Hal::presentGfx()
{
    if (!_display_initialized || _display_renderer != DisplayRenderer::Gfx || _gfx_present_suppressed) {
        return;
    }

    if (_display_asleep) {
        _picture_waiting = true;
        return;
    }
    _busy_at = millis();
    sendCanvas();
#if CHAIN_CAPTAIN_DISPLAY_FPS_DEBUG
    GetHAL().recordDisplayFrame();
#endif
}

void Hal::setGfxPresentSuppressed(bool suppressed)
{
    _gfx_present_suppressed = suppressed;
}

bool Hal::setBackLightBrightness(int brightness)
{
    const int previous    = _backlight_brightness;
    _backlight_brightness = std::clamp(brightness, 0, 100);
    // Asleep, it is applied with the first picture.
    if (_light_waiting || _display_asleep || applyBackLight()) {
        return true;
    }
    _backlight_brightness = previous;
    return false;
}

bool Hal::applyBackLight()
{
    if (LcdRenderers[0] == nullptr || !panel_powered) {
        return false;
    }
    const int level = _backlight_brightness * 255 / 100;
    LcdDisplay.setBrightness(_backlight_brightness == 0 ? 0 : static_cast<std::uint8_t>(std::max(level, DimmestLevel)));
    return true;
}

void Hal::setDisplayAsleep(bool asleep)
{
    if (!_display_initialized || asleep == _display_asleep) {
        return;
    }
    hal::internal::endDeepRest();
    _display_asleep = asleep;
    _touch_keys.reset();
    // It would be seen in the dark.
    hal::internal::ledsSetDark(asleep);
    if (asleep) {
        // Dark before the panel loses its picture.
        _light_waiting = false;
        hal::internal::displayBlankBacklight();
        LcdDisplay.sleep(true);
        hal::internal::touchSetAsleep(true);
        _display_slept_at = millis();
        return;
    }
    if (!panel_powered) {
        if (!hal::internal::displaySetPower(true) && !hal::internal::displaySetPower(true)) {
            ESP_LOGE(Tag, "the panel did not come back");
        }
        // It has already waited, and its picture is lost.
        _display_woke_at = millis() - PanelSleepMs;
        _picture_waiting = true;
    } else {
        if (const std::uint32_t slept = millis() - _display_slept_at; slept < PanelSleepMs) {
            vTaskDelay(pdMS_TO_TICKS(PanelSleepMs - slept));
        }
        LcdDisplay.sleep(false);
        vTaskDelay(pdMS_TO_TICKS(PanelCommandMs));
        _display_woke_at = millis();
    }
    hal::internal::touchSetAsleep(false);
    _light_waiting = true;
    if (_picture_waiting) {
        _picture_waiting = false;
        presentGfx();
    }
}

// The buttons are read in the meantime.
void Hal::updateDisplay(std::uint32_t now)
{
    if (_display_asleep && !hal::internal::isDeepResting()) {
        hal::internal::ledsCheck();
    }
    if (!_light_waiting) {
        return;
    }
    _busy_at = now;
    if (now - _display_woke_at >= PanelSleepMs) {
        _light_waiting = false;
        applyBackLight();
    }
}

bool Hal::setDisplayRotation(int rotation)
{
    if (!_display_initialized || rotation < 0 || rotation > 3) {
        return false;
    }

    // The picture is turned while it is sent.
    _display_rotation = rotation;
    return true;
}

void Hal::showBootSplash()
{
    if (!_display_initialized || _display_renderer != DisplayRenderer::Gfx) {
        return;
    }

    splash::draw(gfxCanvas(), 0.0F, otaCurrentVersion());
    presentGfx();
}
