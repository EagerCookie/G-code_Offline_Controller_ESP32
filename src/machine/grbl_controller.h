#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <map>
#include "../gcode/gcode_parser.h" // for simulation
#include "../../include/config.h"
#include <vector>

enum class GrblConnectionState { Disconnected, Connected };

struct GrblSettings
{
    float values[133] = {0};
    bool present[133] = {false};

    float get(uint8_t index, float defaultValue = 0.0f) const
    {
        return present[index] ? values[index] : defaultValue;
    }
};

enum class GrblState
{
    Unknown, Idle, Run, Hold, Alarm, Door, Check, Home, Sleep
};

const char* grblStateToString(GrblState state);

struct GrblStatus
{
    GrblState state = GrblState::Unknown;
    float x = 0, y = 0, z = 0;       // Work position (WPos)
    float mx = 0, my = 0, mz = 0;    // Machine position (MPos)
    float feedRate = 0;
    float spindleSpeed = 0;
    uint8_t feedOverride = 100;
    uint8_t rapidOverride = 100;
    uint8_t spindleOverride = 100;
};

struct ConsoleEntry
{
    bool isOutgoing;
    String text;
};

class GrblController
{
public:
    GrblController();
    void begin(HardwareSerial& serialPort, unsigned long baud, int8_t rxPin, int8_t txPin);

    void update(); 

    void sendLine(const String& line);
    void requestStatus(); // '?'

    void feedHold();   // '!'
    void cycleStart(); // '~'
    void softReset();  // 0x18
    void unlock();     // "$X"

    void feedOverrideReset();
    void feedOverrideDelta(int8_t delta);
    void setRapidOverride(uint8_t percent);
    void spindleOverrideReset();
    void spindleOverrideDelta(int8_t delta);

    bool hasPendingOk() const;
    bool consumeOk();
    uint32_t getResetCount() const { return resetCount; }
    const GrblStatus& getStatus() const;

    void jog(char axis, float distance, float feedRate);
    void jogCancel();
    void home();
    void setWorkZero();
    void setSpindlePower(float percent, bool clockwise = true);
    void setWorkZeroAxis(char axis); 
    void goToWorkZeroXY();
    void goToWorkZeroZ();
    void probeZ(float maxDistance, float feedRate);

    void requestSettings(); // "$$"

    GrblConnectionState getConnectionState() const;
    bool isSettingsLoaded() const;
    const GrblSettings& getSettings() const;
    String getFirmwareVersion() const;

    float getMaxSpindleSpeed() const { return settings.get(30, GrblDefaults::S30); }
    float getMaxTravelX() const { return settings.get(130, GrblDefaults::S130); }
    float getMaxTravelY() const { return settings.get(131, GrblDefaults::S131); }
    float getMaxTravelZ() const { return settings.get(132, GrblDefaults::S132); }
    bool isLaserMode() const { return settings.get(32, GrblDefaults::S32) > 0.5f; }

    void setSetting(uint8_t index, float value);

    void sendRaw(const String& line);
    std::vector<ConsoleEntry> getConsoleSnapshot() const;
    uint32_t getConsoleVersion() const;
    

    // Simulation
    void beginSimulated();

private:
    HardwareSerial* serial = nullptr;
    String lineBuffer;
    GrblStatus status;
    float wcoX = 0.0f;
    float wcoY = 0.0f;
    float wcoZ = 0.0f;
    String firmwareVersion = "NONE";
    volatile bool okFlag = false;
    volatile bool errorFlag = false;
    volatile uint32_t resetCount = 0;

    void processLine(const String& line);
    void parseStatusReport(const String& line);

    GrblConnectionState connectionState = GrblConnectionState::Disconnected;
    unsigned long lastResponseAt = 0;
    bool hasReceivedAny = false;
    bool homingActive = false;
    bool alarmResetRequired = false;
    unsigned long homingStartedAt = 0;
    static constexpr unsigned long CONNECTION_TIMEOUT_MS = 1000;
    static constexpr unsigned long HOMING_TIMEOUT_MS = 90000;

    GrblSettings settings;
    bool settingsLoaded = false;
    bool settingsRequested = false;

    void parseSettingLine(const String& line); // "$100=80.000"
    void markResponseReceived();
    std::vector<ConsoleEntry> consoleHistory;
    uint32_t consoleVersion = 0;
    static constexpr size_t MAX_CONSOLE_ENTRIES = 100;

    void logConsole(bool outgoing, const String& text);
    void sendRealtimeByte(uint8_t byteCmd);
    void writeSerialByte(uint8_t byteCmd);
    void writeSerialLine(const String& line);

    SemaphoreHandle_t txMutex = nullptr;
    mutable SemaphoreHandle_t consoleMutex = nullptr;

    unsigned long lastStatusRequest = 0;
    static constexpr unsigned long STATUS_INTERVAL_MS = 200;

    // Simulation
    bool simulated = false;
    GCodeParser simParser;

    unsigned long simOkAt = 0;
    static constexpr unsigned long SIM_MOVE_DELAY_MS = 1;
};