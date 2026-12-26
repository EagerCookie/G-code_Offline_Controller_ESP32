#include "app_settings_manager.h"

AppSettingsManager* g_appSettings = nullptr;

AppSettingsManager::AppSettingsManager()
{
    bool opened = prefs.begin("app", false);
    Serial.printf("[Settings] prefs.begin() = %s\n", opened ? "OK" : "FALLO");

    jogFeedRate = prefs.getFloat("jogFeed", JOG_FEED_RATE);
    framingFeedRate = prefs.getFloat("framFeed", FRAMING_FEED_RATE);
    gcodePreviewEnabled = prefs.getBool("preview", true);
    jobRecoveryEnabled = prefs.getBool("jobRecov", false);
    safeZHeight = prefs.getFloat("safeZ", SAFE_Z_HEIGHT);
    framingEnabled = prefs.getBool("framing", FRAMING_ENABLED_DEFAULT);
    language = (AppLanguage)prefs.getUChar("lang", (uint8_t)AppLanguage::English);
    screenSleepEnabled = prefs.getBool("sleepEn", SCREEN_SLEEP_ENABLED_DEFAULT);
    screenSleepMinutes = prefs.getUShort("sleepMin", SCREEN_SLEEP_MINUTES_DEFAULT);
    buzzerEnabled = prefs.getBool("buzzer", BUZZER_ENABLED_DEFAULT);
    ledBrightness = (uint8_t)constrain((int)prefs.getUChar("ledBright", STATUS_LED_BRIGHTNESS_DEFAULT), 0, 100);
    uint8_t rawLedMode = prefs.getUChar("ledMode", STATUS_LED_MODE_DEFAULT);
    ledMode = (rawLedMode <= (uint8_t)LedMode::WorkLight) ? (LedMode)rawLedMode : (LedMode)STATUS_LED_MODE_DEFAULT;
    deviceHostname = prefs.getString("hostname", DEVICE_HOSTNAME_DEFAULT);
    if (deviceHostname.length() == 0)
        deviceHostname = DEVICE_HOSTNAME_DEFAULT;
    Serial.printf("[Settings] Cargado: jogFeed=%.1f framFeed=%.1f preview=%d lang=%d host=%s\n",
        jogFeedRate, framingFeedRate, gcodePreviewEnabled, (int)language, deviceHostname.c_str());

    g_appSettings = this;
}

float AppSettingsManager::getJogFeedRate() const { return jogFeedRate; }

void AppSettingsManager::setJogFeedRate(float value)
{
    jogFeedRate = value;
    bool ok = prefs.putFloat("jogFeed", value);
    Serial.printf("[Settings] putFloat(jogFeed, %.1f) = %s\n", value, ok ? "OK" : "FALLO");
}

float AppSettingsManager::getFramingFeedRate() const { return framingFeedRate; }

void AppSettingsManager::setFramingFeedRate(float value)
{
    framingFeedRate = value;
    prefs.putFloat("framFeed", value);
}

bool AppSettingsManager::isGcodePreviewEnabled() const { return gcodePreviewEnabled; }

void AppSettingsManager::setGcodePreviewEnabled(bool enabled)
{
    gcodePreviewEnabled = enabled;
    prefs.putBool("preview", enabled);
}

bool AppSettingsManager::isJobRecoveryEnabled() const { return jobRecoveryEnabled; }

void AppSettingsManager::setJobRecoveryEnabled(bool enabled)
{
    jobRecoveryEnabled = enabled;
    prefs.putBool("jobRecov", enabled);
}

AppLanguage AppSettingsManager::getLanguage() const { return language; }

void AppSettingsManager::setLanguage(AppLanguage lang)
{
    language = lang;
    prefs.putUChar("lang", (uint8_t)lang);
}

float AppSettingsManager::getSafeZHeight() const { return safeZHeight; }

void AppSettingsManager::setSafeZHeight(float value)
{
    safeZHeight = value;
    prefs.putFloat("safeZ", value);
}

bool AppSettingsManager::isFramingEnabled() const { return framingEnabled; }

void AppSettingsManager::setFramingEnabled(bool enabled)
{
    framingEnabled = enabled;
    prefs.putBool("framing", enabled);
}

bool AppSettingsManager::isScreenSleepEnabled() const { return screenSleepEnabled; }

void AppSettingsManager::setScreenSleepEnabled(bool enabled)
{
    screenSleepEnabled = enabled;
    prefs.putBool("sleepEn", enabled);
}

uint16_t AppSettingsManager::getScreenSleepMinutes() const { return screenSleepMinutes; }

void AppSettingsManager::setScreenSleepMinutes(uint16_t minutes)
{
    screenSleepMinutes = minutes;
    prefs.putUShort("sleepMin", minutes);
}

bool AppSettingsManager::isBuzzerEnabled() const { return buzzerEnabled; }

void AppSettingsManager::setBuzzerEnabled(bool enabled)
{
    buzzerEnabled = enabled;
    prefs.putBool("buzzer", enabled);
}

uint8_t AppSettingsManager::getLedBrightness() const { return ledBrightness; }

void AppSettingsManager::setLedBrightness(uint8_t percent)
{
    ledBrightness = (uint8_t)constrain((int)percent, 0, 100);
    prefs.putUChar("ledBright", ledBrightness);
}

LedMode AppSettingsManager::getLedMode() const { return ledMode; }

void AppSettingsManager::setLedMode(LedMode mode)
{
    uint8_t clamped = (uint8_t)constrain((int)mode, 0, (int)LedMode::WorkLight);
    ledMode = (LedMode)clamped;
    prefs.putUChar("ledMode", clamped);
}

String AppSettingsManager::getHostname() const { return deviceHostname; }

void AppSettingsManager::setHostname(const String& rawHostname)
{
    String clean;
    clean.reserve(32);
    for (size_t i = 0; i < rawHostname.length() && clean.length() < 32; ++i)
    {
        char c = rawHostname[i];
        if (isalnum((unsigned char)c) || c == '-')
            clean += c;
        else if (c == ' ' || c == '_')
        {
            if (clean.length() > 0 && clean[clean.length() - 1] != '-')
                clean += '-';
        }
    }
    while (clean.startsWith("-"))
        clean.remove(0, 1);
    while (clean.endsWith("-"))
        clean.remove(clean.length() - 1);

    deviceHostname = clean.length() ? clean : String(DEVICE_HOSTNAME_DEFAULT);
    prefs.putString("hostname", deviceHostname);
}