#pragma once

#include <Preferences.h>
#include "../../include/config.h"

enum class AppLanguage { Spanish, English, Italian, German};

enum class LedMode : uint8_t
{
    Off = 0,
    Smart = 1,       // 4 subsystems when idle + 4-segment job progress bar
    Subsystems = 2,  // Always 4 subsystem channels (GRBL | Wi-Fi | SD | Tool)
    Beacon = 3,      // All 4 LEDs act as unified status bar / scanner
    WorkLight = 4    // Dimmable warm-white table light (red strobe only on ALARM)
};

class AppSettingsManager
{
public:
    AppSettingsManager();

    float getJogFeedRate() const;
    void setJogFeedRate(float value);

    float getFramingFeedRate() const;
    void setFramingFeedRate(float value);

    bool isGcodePreviewEnabled() const;
    void setGcodePreviewEnabled(bool enabled);

    bool isJobRecoveryEnabled() const;
    void setJobRecoveryEnabled(bool enabled);

    bool isFramingEnabled() const;
    void setFramingEnabled(bool enabled);

    AppLanguage getLanguage() const;
    void setLanguage(AppLanguage lang);

    float getSafeZHeight() const;
    void setSafeZHeight(float value);
    
    bool isScreenSleepEnabled() const;
    void setScreenSleepEnabled(bool enabled);

    uint16_t getScreenSleepMinutes() const;
    void setScreenSleepMinutes(uint16_t minutes);
    bool isBuzzerEnabled() const;
    void setBuzzerEnabled(bool enabled);

    uint8_t getLedBrightness() const;
    void setLedBrightness(uint8_t percent);

    LedMode getLedMode() const;
    void setLedMode(LedMode mode);

    String getHostname() const;
    void setHostname(const String& hostname);

private:
    Preferences prefs;
    bool screenSleepEnabled = SCREEN_SLEEP_ENABLED_DEFAULT;
    uint16_t screenSleepMinutes = SCREEN_SLEEP_MINUTES_DEFAULT;
    float jogFeedRate = JOG_FEED_RATE;
    float framingFeedRate = FRAMING_FEED_RATE;
    bool gcodePreviewEnabled = true;
    bool jobRecoveryEnabled = false;
    float safeZHeight = SAFE_Z_HEIGHT;
    bool framingEnabled = FRAMING_ENABLED_DEFAULT;
    bool buzzerEnabled = BUZZER_ENABLED_DEFAULT;
    uint8_t ledBrightness = STATUS_LED_BRIGHTNESS_DEFAULT;
    LedMode ledMode = (LedMode)STATUS_LED_MODE_DEFAULT;
    String deviceHostname = DEVICE_HOSTNAME_DEFAULT;
    AppLanguage language = AppLanguage::English;
};

extern AppSettingsManager* g_appSettings;