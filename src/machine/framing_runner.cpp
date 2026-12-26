#include "framing_runner.h"

namespace
{
    struct ScopedLock
    {
        SemaphoreHandle_t mtx;
        bool locked = false;
        explicit ScopedLock(SemaphoreHandle_t m) : mtx(m)
        {
            if (mtx)
                locked = (xSemaphoreTake(mtx, portMAX_DELAY) == pdTRUE);
        }
        ~ScopedLock()
        {
            if (locked && mtx)
                xSemaphoreGive(mtx);
        }
    };
}

FramingRunner::FramingRunner(GrblController& grbl) : grbl(grbl)
{
    stateMutex = xSemaphoreCreateMutex();
}

void FramingRunner::start(float minX, float minY, float maxX, float maxY, float newFeedRate, float power)
{
    ScopedLock lock(stateMutex);

    feedRate = newFeedRate;

    // Complete perimeter: 4 corners and back to the starting point
    steps[0] = { minX, minY };
    steps[1] = { maxX, minY };
    steps[2] = { maxX, maxY };
    steps[3] = { minX, maxY };
    steps[4] = { minX, minY };

    stepCount = 5;
    currentStep = 0;
    frameResetCount = grbl.getResetCount();
    paused = false;
    stopping = false;
    waitingForIdle = false;
    sawActiveMotion = false;

    // Wait for M3/M5 "ok" before streaming the first perimeter corner move.
    grbl.setSpindlePower(power);
    waitingForOk = true;
    running = true;
}

void FramingRunner::pause()
{
    ScopedLock lock(stateMutex);
    if (!running || paused || stopping)
        return;

    paused = true;
    grbl.feedHold();
}

void FramingRunner::resume()
{
    ScopedLock lock(stateMutex);
    if (!running || !paused || stopping)
        return;

    paused = false;
    grbl.cycleStart();
}

void FramingRunner::stop()
{
    ScopedLock lock(stateMutex);
    if (!running)
        return;

    const GrblState st = grbl.getStatus().state;

    // Second STOP press while decelerating forces an immediate soft reset,
    // and an already-idle controller does not need a Feed Hold phase.
    if (stopping || st == GrblState::Idle)
    {
        running = false;
        paused = false;
        stopping = false;
        waitingForOk = false;
        waitingForIdle = false;
        if (st != GrblState::Idle)
            grbl.softReset();
        else
            grbl.setSpindlePower(0.0f);
        return;
    }

    // Decelerate smoothly via Feed Hold first; update() flushes the buffer with
    // softReset once GRBL reaches Hold so framing aborts without ALARM:3.
    stopping = true;
    paused = false;
    waitingForOk = false;
    waitingForIdle = false;
    stopStartedAt = millis();
    grbl.feedHold();
}

bool FramingRunner::isRunning() const
{
    ScopedLock lock(stateMutex);
    return running;
}

bool FramingRunner::isPaused() const
{
    ScopedLock lock(stateMutex);
    return running && paused;
}

bool FramingRunner::isStopping() const
{
    ScopedLock lock(stateMutex);
    return running && stopping;
}

void FramingRunner::sendNextStep()
{
    if (currentStep >= stepCount)
    {
        grbl.setSpindlePower(0.0f);
        waitingForIdle = true;
        idleWaitStartedAt = millis();
        const GrblState st = grbl.getStatus().state;
        sawActiveMotion = (st == GrblState::Run || st == GrblState::Hold);
        return;
    }

    const Point& p = steps[currentStep];

    String cmd = "G90 G1 X" + String(p.x, 3) + " Y" + String(p.y, 3) + " F" + String(feedRate, 0);

    grbl.sendLine(cmd);
    waitingForOk = true;
    currentStep++;
}

void FramingRunner::update()
{
    ScopedLock lock(stateMutex);
    if (!running)
        return;

    const GrblState grblState = grbl.getStatus().state;
    if (grbl.getResetCount() != frameResetCount ||
        grblState == GrblState::Alarm ||
        grbl.getConnectionState() == GrblConnectionState::Disconnected)
    {
        running = false;
        paused = false;
        stopping = false;
        waitingForOk = false;
        waitingForIdle = false;
        return;
    }

    if (stopping)
    {
        if (grblState == GrblState::Hold ||
            grblState == GrblState::Idle ||
            (millis() - stopStartedAt >= STOP_HOLD_TIMEOUT_MS))
        {
            if (grblState != GrblState::Idle)
                grbl.softReset();
            else
                grbl.setSpindlePower(0.0f);

            running = false;
            paused = false;
            stopping = false;
            waitingForOk = false;
            waitingForIdle = false;
        }
        return;
    }

    if (paused)
        return;

    if (waitingForIdle)
    {
        if (grblState == GrblState::Run || grblState == GrblState::Hold)
            sawActiveMotion = true;

        if (grblState == GrblState::Idle &&
            (sawActiveMotion || (millis() - idleWaitStartedAt >= IDLE_FALLBACK_MS)))
        {
            running = false;
            waitingForIdle = false;
        }
        return;
    }

    if (waitingForOk)
    {
        if (!grbl.hasPendingOk())
            return;

        grbl.consumeOk();
        waitingForOk = false;
    }

    sendNextStep();
}