#include "status_led_manager.h"
#include <esp32-hal-rgb-led.h>
#include <esp32-hal-rmt.h>
#include <math.h>
#include <string.h>

StatusLedManager::StatusLedManager(uint8_t dataPin) : pin(dataPin)
{
    memset(lastPixels, 0xFF, sizeof(lastPixels));
}

void StatusLedManager::begin()
{
#if ENABLE_WS2812
    // Reserve 2 RMT memory blocks (128 symbols >= 4 * 24 symbols for WS2812B)
    initialized = rmtInit(pin, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_2, 10000000);
    if (!initialized)
        return;

    rmtSetEOT(pin, 0);

    RgbColor boot[STATUS_LED_COUNT];
    if (mode != LedMode::Off)
    {
        for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
            boot[i] = {0, 0, 120};
    }
    writePixels(boot);
#endif
}

void StatusLedManager::setMaxBrightness(uint8_t percent)
{
    uint8_t clamped = (uint8_t)constrain((int)percent, 0, 100);
    if (clamped == maxBrightness)
        return;

    maxBrightness = clamped;
    forceRedraw = true;
    lastFrameAt = 0;
}

void StatusLedManager::setMode(LedMode newMode)
{
    if (newMode == mode)
        return;

    mode = newMode;
    forceRedraw = true;
    lastFrameAt = 0;
}

void StatusLedManager::setColorOrder(uint8_t order)
{
    if (order == colorOrder)
        return;

    colorOrder = order;
    forceRedraw = true;
    lastFrameAt = 0;
}

void StatusLedManager::notifyJobCompleted()
{
    completedUntil = millis() + 3000UL;
}

uint8_t StatusLedManager::scaleChannel(uint8_t value) const
{
    if (maxBrightness == 0 || value == 0)
        return 0;

    uint16_t scaled = ((uint16_t)value * (uint16_t)maxBrightness + 50U) / 100U;
    return (uint8_t)min<uint16_t>(scaled, 255U);
}

void StatusLedManager::renderScanner(unsigned long now, uint8_t r, uint8_t g, uint8_t b, unsigned long stepMs, RgbColor pixels[STATUS_LED_COUNT]) const
{
    static constexpr uint8_t SEQ[6] = {0, 1, 2, 3, 2, 1};
    uint8_t active = SEQ[(now / stepMs) % 6UL];
    for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
    {
        if (i == active)
            pixels[i] = {r, g, b};
        else
            pixels[i] = {(uint8_t)(r / 10), (uint8_t)(g / 10), (uint8_t)(b / 10)};
    }
}

void StatusLedManager::renderSubsystems(unsigned long now, const StatusLedState& state, RgbColor pixels[STATUS_LED_COUNT]) const
{
    // LED 0: GRBL machine state
    if (!state.grblConnected)
    {
        float phase = (now % 2000UL) / 2000.0f;
        float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);
        pixels[0] = {0, 0, (uint8_t)(25 + wave * 190.0f)};
    }
    else if (state.grblState == GrblState::Hold || state.grblState == GrblState::Door)
    {
        bool on = ((now / 450UL) % 2UL) == 0;
        pixels[0] = on ? RgbColor{230, 125, 0} : RgbColor{0, 0, 0};
    }
    else if (state.grblState == GrblState::Run || state.jobState == JobState::Running)
    {
        float phase = (now % 1400UL) / 1400.0f;
        float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);
        pixels[0] = {0, (uint8_t)(50 + wave * 185.0f), 0};
    }
    else if (state.grblState == GrblState::Home)
    {
        bool on = ((now / 200UL) % 2UL) == 0;
        pixels[0] = on ? RgbColor{0, 195, 240} : RgbColor{0, 35, 50};
    }
    else
    {
        pixels[0] = {0, 180, 0};
    }

    // LED 1: Wi-Fi connection quality
    if (state.wifiApMode)
        pixels[1] = {0, 140, 230};
    else if (state.wifiConnected)
    {
        if (state.wifiRssi >= -68) pixels[1] = {0, 180, 0};
        else if (state.wifiRssi >= -79) pixels[1] = {220, 145, 0};
        else pixels[1] = {230, 50, 0};
    }
    else
        pixels[1] = {210, 0, 0};

    // LED 2: SD storage status (flickers cyan during active job read)
    if (!state.sdOk)
        pixels[2] = {210, 0, 0};
    else if (state.jobState == JobState::Running)
        pixels[2] = (((now / 250UL) % 2UL) == 0) ? RgbColor{0, 210, 140} : RgbColor{0, 110, 60};
    else
        pixels[2] = {0, 180, 0};

    // LED 3: Tool mode ($32): warm orange-red = Laser armed, cool cyan-white = Spindle
    if (!state.grblConnected)
        pixels[3] = {0, 0, 0};
    else if (state.laserMode)
        pixels[3] = {235, 65, 0};
    else
        pixels[3] = {90, 175, 235};
}

void StatusLedManager::update(const StatusLedState& state)
{
#if ENABLE_WS2812
    if (!initialized)
        return;

    unsigned long now = millis();
    if (!forceRedraw && (now - lastFrameAt < FRAME_INTERVAL_MS))
        return;
    lastFrameAt = now;
    forceRedraw = false;

    RgbColor pixels[STATUS_LED_COUNT];

    if (mode == LedMode::Off)
    {
        writePixels(pixels);
        return;
    }

    // Critical safety overrides (ALARM / Error) apply across all active LED modes
    if ((state.grblConnected && state.grblState == GrblState::Alarm) || state.jobState == JobState::Error)
    {
        bool phaseA = ((now / 150UL) % 2UL) == 0;
        for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
        {
            bool lit = ((i % 2) == 0) ? phaseA : !phaseA;
            pixels[i] = lit ? RgbColor{255, 0, 0} : RgbColor{20, 0, 0};
        }
        writePixels(pixels);
        return;
    }

    if (mode == LedMode::WorkLight)
    {
        for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
            pixels[i] = {255, 225, 185};
        writePixels(pixels);
        return;
    }

    if (state.otaActive)
    {
        renderScanner(now, 190, 0, 235, 110UL, pixels);
        writePixels(pixels);
        return;
    }

    if (mode == LedMode::Subsystems)
    {
        renderSubsystems(now, state, pixels);
        writePixels(pixels);
        return;
    }

    // Shared special animations for Smart & Beacon modes
    if (completedUntil != 0 && (long)(completedUntil - now) > 0)
    {
        for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
        {
            float phase = fmodf((now % 700UL) / 700.0f + i * 0.22f, 1.0f);
            float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);
            pixels[i] = {0, (uint8_t)(70 + wave * 185.0f), (uint8_t)(30 + wave * 150.0f)};
        }
        writePixels(pixels);
        return;
    }

    if (state.grblState == GrblState::Home)
    {
        renderScanner(now, 0, 195, 240, 130UL, pixels);
        writePixels(pixels);
        return;
    }

    if (state.framingActive)
    {
        renderScanner(now, 175, 220, 0, 130UL, pixels);
        writePixels(pixels);
        return;
    }

    if (mode == LedMode::Beacon)
    {
        if (!state.grblConnected)
        {
            float phase = (now % 2000UL) / 2000.0f;
            float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);
            uint8_t b = (uint8_t)(20 + wave * 185.0f);
            for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i) pixels[i] = {0, 0, b};
        }
        else if (state.jobState == JobState::Paused || state.grblState == GrblState::Hold || state.grblState == GrblState::Door)
        {
            bool on = ((now / 450UL) % 2UL) == 0;
            for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i) pixels[i] = on ? RgbColor{230, 125, 0} : RgbColor{20, 10, 0};
        }
        else if (state.jobState == JobState::Running || state.grblState == GrblState::Run)
        {
            for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
            {
                float phase = fmodf((now % 1400UL) / 1400.0f + i * 0.18f, 1.0f);
                float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);
                pixels[i] = {0, (uint8_t)(45 + wave * 195.0f), (uint8_t)(wave * 40.0f)};
            }
        }
        else
        {
            for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i) pixels[i] = {0, 170, 0};
        }
        writePixels(pixels);
        return;
    }

    // Default: LedMode::Smart (4-segment job progress bar during Running/Paused, 4 subsystems when idle)
    if (state.jobState == JobState::Running || state.jobState == JobState::Paused)
    {
        float pct = constrain(state.jobPercent, 0.0f, 100.0f);
        float phase = (now % 1400UL) / 1400.0f;
        float wave = 0.5f - 0.5f * cosf(phase * 2.0f * (float)M_PI);

        bool paused = (state.jobState == JobState::Paused ||
                       state.grblState == GrblState::Hold ||
                       state.grblState == GrblState::Door);
        bool blinkOn = ((now / 450UL) % 2UL) == 0;

        for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
        {
            float segStart = i * 25.0f;
            float segEnd = segStart + 25.0f;

            if (pct >= segEnd)
            {
                pixels[i] = paused
                    ? (blinkOn ? RgbColor{230, 125, 0} : RgbColor{35, 18, 0})
                    : RgbColor{0, 210, 45};
            }
            else if (pct > segStart || (i == 0 && pct <= 0.0f))
            {
                if (paused)
                    pixels[i] = blinkOn ? RgbColor{230, 125, 0} : RgbColor{35, 18, 0};
                else
                    pixels[i] = {0, (uint8_t)(70 + wave * 175.0f), (uint8_t)(35 + wave * 110.0f)};
            }
            else
            {
                pixels[i] = {0, 16, 8};
            }
        }
    }
    else
    {
        renderSubsystems(now, state, pixels);
    }

    writePixels(pixels);
#else
    (void)state;
#endif
}

void StatusLedManager::getPixelRgb(uint8_t index, uint8_t& r, uint8_t& g, uint8_t& b) const
{
    if (index >= STATUS_LED_COUNT) { r = g = b = 0; return; }
    r = rawPixels[index][0];
    g = rawPixels[index][1];
    b = rawPixels[index][2];
}

void StatusLedManager::writePixels(const RgbColor pixels[STATUS_LED_COUNT])
{
    uint8_t scaled[STATUS_LED_COUNT][3];
    bool changed = false;

    for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
    {
        rawPixels[i][0] = pixels[i].r;
        rawPixels[i][1] = pixels[i].g;
        rawPixels[i][2] = pixels[i].b;
        scaled[i][0] = scaleChannel(pixels[i].r);
        scaled[i][1] = scaleChannel(pixels[i].g);
        scaled[i][2] = scaleChannel(pixels[i].b);

        if (scaled[i][0] != lastPixels[i][0] ||
            scaled[i][1] != lastPixels[i][1] ||
            scaled[i][2] != lastPixels[i][2])
        {
            changed = true;
        }
    }

    if (!changed)
        return;

    memcpy(lastPixels, scaled, sizeof(lastPixels));

    rmt_data_t ledData[STATUS_LED_COUNT * 24];
    size_t sym = 0;

    for (uint8_t i = 0; i < STATUS_LED_COUNT; ++i)
    {
        const uint8_t r = scaled[i][0];
        const uint8_t g = scaled[i][1];
        const uint8_t b = scaled[i][2];

        int color[3] = {g, r, b};
        switch (colorOrder)
        {
            case LED_COLOR_ORDER_RGB: color[0] = r; color[1] = g; color[2] = b; break;
            case LED_COLOR_ORDER_BGR: color[0] = b; color[1] = g; color[2] = r; break;
            case LED_COLOR_ORDER_BRG: color[0] = b; color[1] = r; color[2] = g; break;
            case LED_COLOR_ORDER_RBG: color[0] = r; color[1] = b; color[2] = g; break;
            case LED_COLOR_ORDER_GBR: color[0] = g; color[1] = b; color[2] = r; break;
            default: break; // GRB
        }

        for (int col = 0; col < 3; ++col)
        {
            for (int bit = 0; bit < 8; ++bit)
            {
                if (color[col] & (1 << (7 - bit)))
                {
                    ledData[sym].level0 = 1;
                    ledData[sym].duration0 = 8; // 0.8us
                    ledData[sym].level1 = 0;
                    ledData[sym].duration1 = 4; // 0.4us
                }
                else
                {
                    ledData[sym].level0 = 1;
                    ledData[sym].duration0 = 4; // 0.4us
                    ledData[sym].level1 = 0;
                    ledData[sym].duration1 = 8; // 0.8us
                }
                sym++;
            }
        }
    }

    rmtWrite(pin, ledData, RMT_SYMBOLS_OF(ledData), RMT_WAIT_FOR_EVER);
}
