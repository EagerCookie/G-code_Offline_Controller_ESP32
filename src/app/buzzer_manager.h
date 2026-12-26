#pragma once

#include <Arduino.h>
#include "../../include/config.h"

class BuzzerManager
{
public:
    void begin();
    void update();

    void beep();

    void setEnabled(bool enabled);
    bool isEnabled() const;
    void playCompletionMelody();
    void playAlarmTone();

private:
    void writeOutput(bool on);

    bool enabled = BUZZER_ENABLED_DEFAULT;
    bool active = false;
    unsigned long stopAt = 0;

#if BUZZER_IS_ACTIVE
    struct MelodyStep { bool on; uint16_t durationMs; };

    static constexpr uint8_t COMPLETION_LENGTH = 5;
    MelodyStep completionMelody[COMPLETION_LENGTH] = {
        { true,  80 },
        { false, 70 },
        { true,  80 },
        { false, 70 },
        { true,  280 }
    };

    static constexpr uint8_t ALARM_LENGTH = 3;
    MelodyStep alarmMelody[ALARM_LENGTH] = {
        { true,  180 },
        { false, 80 },
        { true,  260 }
    };

    const MelodyStep* currentMelody = nullptr;
    uint8_t currentMelodyLength = 0;
#else
    struct MelodyNote { uint32_t frequency; uint16_t durationMs; };

    static constexpr uint8_t COMPLETION_LENGTH = 4;
    MelodyNote completionMelody[COMPLETION_LENGTH] = {
        { 1047, 85 },
        { 1319, 85 },
        { 1568, 85 },
        { 2093, 190 }
    };

    static constexpr uint8_t ALARM_LENGTH = 3;
    MelodyNote alarmMelody[ALARM_LENGTH] = {
        { 740, 130 },
        { 0,    50 },
        { 523, 210 }
    };

    const MelodyNote* currentMelody = nullptr;
    uint8_t currentMelodyLength = 0;
#endif

    bool playingMelody = false;
    uint8_t melodyIndex = 0;
    unsigned long melodyNoteEndsAt = 0;
};
