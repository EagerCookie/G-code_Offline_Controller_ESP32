#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "grbl_controller.h"

class FramingRunner
{
public:
    FramingRunner(GrblController& grbl);

    void start(float minX, float minY, float maxX, float maxY, float feedRate, float power = 0.0f);
    void pause();
    void resume();
    void stop();
    void update();

    bool isRunning() const;
    bool isPaused() const;
    bool isStopping() const;

private:
    GrblController& grbl;
    mutable SemaphoreHandle_t stateMutex = nullptr;

    struct Point { float x, y; };
    static constexpr uint8_t MAX_STEPS = 5;
    static constexpr unsigned long IDLE_FALLBACK_MS = 600;
    static constexpr unsigned long STOP_HOLD_TIMEOUT_MS = 1200;

    Point steps[MAX_STEPS];
    uint8_t stepCount = 0;
    uint8_t currentStep = 0;

    bool running = false;
    bool paused = false;
    bool stopping = false;
    bool waitingForOk = false;
    bool waitingForIdle = false;
    bool sawActiveMotion = false;
    float feedRate = 0;
    uint32_t frameResetCount = 0;
    unsigned long idleWaitStartedAt = 0;
    unsigned long stopStartedAt = 0;

    void sendNextStep();
};