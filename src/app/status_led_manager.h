#pragma once

#include <Arduino.h>
#include "../../include/config.h"
#include "app_settings_manager.h"
#include "../machine/grbl_controller.h"
#include "../gcode/gcode_job_runner.h"

struct StatusLedState
{
    bool grblConnected = false;
    GrblState grblState = GrblState::Unknown;
    JobState jobState = JobState::Idle;
    float jobPercent = 0.0f;
    bool framingActive = false;
    bool otaActive = false;
    bool sdOk = false;
    bool wifiConnected = false;
    bool wifiApMode = false;
    int32_t wifiRssi = -100;
    bool laserMode = false;
};

class StatusLedManager
{
public:
    explicit StatusLedManager(uint8_t dataPin);

    void begin();
    void setMaxBrightness(uint8_t percent);
    uint8_t getMaxBrightness() const { return maxBrightness; }
    void setMode(LedMode newMode);
    LedMode getMode() const { return mode; }
    void setColorOrder(uint8_t order);
    uint8_t getColorOrder() const { return colorOrder; }
    void getPixelRgb(uint8_t index, uint8_t& r, uint8_t& g, uint8_t& b) const;
    void notifyJobCompleted();
    void update(const StatusLedState& state);

private:
    struct RgbColor
    {
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
    };

    uint8_t pin;
    uint8_t maxBrightness = STATUS_LED_BRIGHTNESS_DEFAULT;
    LedMode mode = (LedMode)STATUS_LED_MODE_DEFAULT;
    uint8_t colorOrder = WS2812_COLOR_ORDER;
    unsigned long lastFrameAt = 0;
    unsigned long completedUntil = 0;

    uint8_t lastPixels[STATUS_LED_COUNT][3];
    uint8_t rawPixels[STATUS_LED_COUNT][3] = {{0}};
    bool initialized = false;
    bool forceRedraw = true;

    static constexpr unsigned long FRAME_INTERVAL_MS = 33;

    void writePixels(const RgbColor pixels[STATUS_LED_COUNT]);
    uint8_t scaleChannel(uint8_t value) const;
    void renderScanner(unsigned long now, uint8_t r, uint8_t g, uint8_t b, unsigned long stepMs, RgbColor pixels[STATUS_LED_COUNT]) const;
    void renderSubsystems(unsigned long now, const StatusLedState& state, RgbColor pixels[STATUS_LED_COUNT]) const;
};
