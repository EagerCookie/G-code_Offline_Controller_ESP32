#include "buzzer_manager.h"
#include "../../include/pins.h"

void BuzzerManager::writeOutput(bool on)
{
    if (BUZZER_PIN < 0)
        return;

#if BUZZER_IS_ACTIVE
    digitalWrite(BUZZER_PIN, on ? BUZZER_ACTIVE_LEVEL : !BUZZER_ACTIVE_LEVEL);
#else
    ledcWriteTone(BUZZER_PIN, on ? BUZZER_FREQUENCY : 0);
#endif
}

void BuzzerManager::begin()
{
    if (BUZZER_PIN >= 0)
    {
#if BUZZER_IS_ACTIVE
        pinMode(BUZZER_PIN, OUTPUT);
        writeOutput(false);
#else
        ledcAttach(BUZZER_PIN, BUZZER_FREQUENCY, 8);
        ledcWriteTone(BUZZER_PIN, 0);
#endif
    }
}

void BuzzerManager::setEnabled(bool value)
{
    enabled = value;
    if (!enabled)
    {
        active = false;
        playingMelody = false;
        writeOutput(false);
    }
}

bool BuzzerManager::isEnabled() const { return enabled; }

void BuzzerManager::beep()
{
    if (!enabled || BUZZER_PIN < 0 || playingMelody)
        return;

    writeOutput(true);
    active = true;
    stopAt = millis() + BUZZER_DURATION_MS;
}

void BuzzerManager::update()
{
    if (playingMelody && currentMelody != nullptr)
    {
        if (millis() >= melodyNoteEndsAt)
        {
            if (melodyIndex >= currentMelodyLength)
            {
                writeOutput(false);
                playingMelody = false;
                currentMelody = nullptr;
            }
            else
            {
#if BUZZER_IS_ACTIVE
                writeOutput(currentMelody[melodyIndex].on);
#else
                ledcWriteTone(BUZZER_PIN, currentMelody[melodyIndex].frequency);
#endif
                melodyNoteEndsAt = millis() + currentMelody[melodyIndex].durationMs;
                melodyIndex++;
            }
        }

        return;
    }

    if (active && millis() >= stopAt)
    {
        writeOutput(false);
        active = false;
    }
}

void BuzzerManager::playCompletionMelody()
{
    if (!enabled || BUZZER_PIN < 0)
        return;

    active = false;
    currentMelody = completionMelody;
    currentMelodyLength = COMPLETION_LENGTH;
    playingMelody = true;
    melodyIndex = 0;
    melodyNoteEndsAt = 0;
}

void BuzzerManager::playAlarmTone()
{
    if (!enabled || BUZZER_PIN < 0)
        return;

    active = false;
    currentMelody = alarmMelody;
    currentMelodyLength = ALARM_LENGTH;
    playingMelody = true;
    melodyIndex = 0;
    melodyNoteEndsAt = 0;
}
