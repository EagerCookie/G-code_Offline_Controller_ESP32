#include "grbl_controller.h"

namespace
{
    struct MutexGuard
    {
        SemaphoreHandle_t mtx;
        bool locked = false;
        explicit MutexGuard(SemaphoreHandle_t m) : mtx(m)
        {
            if (mtx)
                locked = (xSemaphoreTake(mtx, portMAX_DELAY) == pdTRUE);
        }
        ~MutexGuard()
        {
            if (locked && mtx)
                xSemaphoreGive(mtx);
        }
    };
}

GrblController::GrblController()
{
    txMutex = xSemaphoreCreateMutex();
    consoleMutex = xSemaphoreCreateMutex();
}

void GrblController::writeSerialByte(uint8_t byteCmd)
{
    if (!serial)
        return;
    MutexGuard lock(txMutex);
    serial->write(byteCmd);
}

void GrblController::writeSerialLine(const String& line)
{
    if (!serial)
        return;
    MutexGuard lock(txMutex);
    serial->print(line);
    serial->print('\n');
}

void GrblController::begin(HardwareSerial &serialPort, unsigned long baud, int8_t rxPin, int8_t txPin)
{
    serial = &serialPort;
    serial->begin(baud, SERIAL_8N1, rxPin, txPin);
}

void GrblController::beginSimulated()
{
    simulated = true;
    status.state = GrblState::Idle;
    connectionState = GrblConnectionState::Connected;

    // Typical example values, to be able to test the UI without real hardware
    settings.values[100] = 80.0f;  settings.present[100] = true; // steps/mm X
    settings.values[101] = 80.0f;  settings.present[101] = true; // steps/mm Y
    settings.values[102] = 400.0f; settings.present[102] = true; // steps/mm Z
    settings.values[110] = 1000.0f; settings.present[110] = true; // max rate X
    settings.values[111] = 1000.0f; settings.present[111] = true; // max rate Y
    settings.values[112] = 500.0f;  settings.present[112] = true; // max rate Z
    settings.values[130] = 300.0f;  settings.present[130] = true; // max travel X
    settings.values[131] = 200.0f;  settings.present[131] = true; // max travel Y
    settings.values[132] = 100.0f;  settings.present[132] = true; // max travel Z
    settings.values[32] = 1.0f;     settings.present[32] = true; // laser mode
    firmwareVersion = "Grbl 1.1h (simulated)";
    settingsLoaded = true;
}

void GrblController::sendLine(const String &line)
{
    okFlag = false;
    errorFlag = false;

    String trimmed = line;
    trimmed.trim();
    if (trimmed.startsWith("$") && trimmed.indexOf('=') > 0)
        parseSettingLine(trimmed);
    else if (!simulated && connectionState == GrblConnectionState::Connected && trimmed.equalsIgnoreCase("$H"))
    {
        // Classic AVR GRBL pauses '?' status responses during $H; enter Home immediately so UI/LEDs stay synced
        homingActive = true;
        homingStartedAt = millis();
        status.state = GrblState::Home;
    }

    logConsole(true, line);

    if (simulated)
    {
        GCodeCommand command = simParser.parseLine(line);

        if (command.hasTarget)
        {
            status.x = command.target.x;
            status.y = command.target.y;
            status.z = command.target.z;
        }

        status.feedRate = command.feedRate;
        status.spindleSpeed = command.spindleSpeed;

        status.state = GrblState::Run;
        simOkAt = millis() + SIM_MOVE_DELAY_MS;
        return;
    }

    writeSerialLine(line);
}

void GrblController::requestStatus()
{
    if (simulated)
        return;
    writeSerialByte('?');
}
void GrblController::feedHold()
{
    if (simulated)
    {
        status.state = GrblState::Hold;
        return;
    }
    sendRealtimeByte('!');
}
void GrblController::cycleStart()
{
    if (simulated)
    {
        status.state = GrblState::Run;
        return;
    }
    sendRealtimeByte('~');
}
void GrblController::softReset()
{
    logConsole(true, "[CTRL-X] 0x18 (Soft Reset)");
    okFlag = false;
    errorFlag = false;
    homingActive = false;
    alarmResetRequired = false;
    lastResponseAt = millis();
    status.feedOverride = 100;
    status.rapidOverride = 100;
    status.spindleOverride = 100;
    if (simulated)
    {
        status.state = GrblState::Idle;
        simOkAt = 0;
        resetCount++;
        return;
    }
    writeSerialByte(0x18);
}

void GrblController::sendRealtimeByte(uint8_t byteCmd)
{
    if (!serial)
        return;
    MutexGuard lock(txMutex);
    serial->write(byteCmd);
    serial->write('?');
}

void GrblController::feedOverrideReset()
{
    status.feedOverride = 100;
    if (!simulated)
        sendRealtimeByte(0x90);
}

void GrblController::feedOverrideDelta(int8_t delta)
{
    if (simulated)
    {
        status.feedOverride = (uint8_t)constrain((int)status.feedOverride + delta, 10, 200);
        return;
    }
    uint8_t cmd = 0;
    if (delta == 10) cmd = 0x91;
    else if (delta == -10) cmd = 0x92;
    else if (delta == 1) cmd = 0x93;
    else if (delta == -1) cmd = 0x94;
    if (cmd != 0)
        sendRealtimeByte(cmd);
}

void GrblController::setRapidOverride(uint8_t percent)
{
    uint8_t cmd = 0x95;
    uint8_t clamped = 100;
    if (percent <= 25) { cmd = 0x97; clamped = 25; }
    else if (percent <= 50) { cmd = 0x96; clamped = 50; }
    status.rapidOverride = clamped;
    if (!simulated)
        sendRealtimeByte(cmd);
}

void GrblController::spindleOverrideReset()
{
    status.spindleOverride = 100;
    if (!simulated)
        sendRealtimeByte(0x99);
}

void GrblController::spindleOverrideDelta(int8_t delta)
{
    if (simulated)
    {
        status.spindleOverride = (uint8_t)constrain((int)status.spindleOverride + delta, 10, 200);
        return;
    }
    uint8_t cmd = 0;
    if (delta == 10) cmd = 0x9A;
    else if (delta == -10) cmd = 0x9B;
    else if (delta == 1) cmd = 0x9C;
    else if (delta == -1) cmd = 0x9D;
    if (cmd != 0)
        sendRealtimeByte(cmd);
}

bool GrblController::hasPendingOk() const { return okFlag || errorFlag; }

bool GrblController::consumeOk()
{
    bool wasOk = okFlag;
    okFlag = false;
    errorFlag = false;
    return wasOk;
}

const GrblStatus &GrblController::getStatus() const { return status; }

void GrblController::update()
{
    if (simulated)
    {
        if (simOkAt != 0 && millis() >= simOkAt)
        {
            okFlag = true;
            simOkAt = 0;

            if (status.state == GrblState::Run)
                status.state = GrblState::Idle;
        }
        return;
    }

    if (!serial)
        return;

    while (serial->available())
    {
        char c = serial->read();

        if (c == '\n' || c == '\r')
        {
            if (lineBuffer.length() > 0)
            {
                processLine(lineBuffer);
                lineBuffer = "";
            }
        }
        else
        {
            lineBuffer += c;
            if (lineBuffer.length() > 128)
                lineBuffer = "";
        }
    }

    if (millis() - lastStatusRequest > STATUS_INTERVAL_MS)
    {
        requestStatus();
        lastStatusRequest = millis();
    }

    if (homingActive && (millis() - homingStartedAt > HOMING_TIMEOUT_MS))
    {
        homingActive = false;
    }

    // Disconnection detection: if nothing has arrived for too long, the link has gone down
    // Classic AVR GRBL also pauses '?' during homing ($H) and critical ALARM ([MSG:Reset to continue])
    if (hasReceivedAny && connectionState == GrblConnectionState::Connected && !alarmResetRequired)
    {
        const unsigned long timeoutMs = homingActive ? HOMING_TIMEOUT_MS : CONNECTION_TIMEOUT_MS;
        if (millis() - lastResponseAt > timeoutMs)
        {
            homingActive = false;
            connectionState = GrblConnectionState::Disconnected;
            settingsLoaded = false;
        }
    }
}

void GrblController::processLine(const String &line)
{
    markResponseReceived();
    bool isStatusReport = line.startsWith("<") && line.endsWith(">");

    if (!isStatusReport)
        logConsole(false, line);

    if (isStatusReport)
    {
        parseStatusReport(line);
        return;
    }


    if (line == "ok")
    {
        okFlag = true;
        alarmResetRequired = false;

        if (homingActive)
        {
            homingActive = false;
            if (status.state == GrblState::Home)
                status.state = GrblState::Idle;
            requestStatus();
        }

        if (settingsRequested && !settingsLoaded)
            settingsLoaded = true; // The ok that follows $$ indicates that all lines have arrived

        return;
    }
    if (line.startsWith("error:"))
    {
        errorFlag = true;
        if (homingActive)
        {
            homingActive = false;
            if (status.state == GrblState::Home)
                status.state = GrblState::Unknown;
            requestStatus();
        }
        return;
    }
    if (line.startsWith("ALARM:"))
    {
        homingActive = false;
        status.state = GrblState::Alarm;
        if (line.startsWith("ALARM:1") || line.startsWith("ALARM:2") || line.startsWith("ALARM:3"))
            alarmResetRequired = true;
        return;
    }

    if (line.indexOf("Reset to continue") >= 0)
    {
        homingActive = false;
        alarmResetRequired = true;
        status.state = GrblState::Alarm;
        return;
    }

    if (line.startsWith("Grbl"))
    {
        homingActive = false;
        alarmResetRequired = false;
        firmwareVersion = line; // ej: "Grbl 1.1h ['$' for help]"
        settingsRequested = false;
        okFlag = false;
        errorFlag = false;
        resetCount++;
        status.feedOverride = 100;
        status.rapidOverride = 100;
        status.spindleOverride = 100;
        if (status.state != GrblState::Alarm)
            status.state = GrblState::Unknown;
        return;
    }

    if (line.startsWith("$") && line.indexOf('=') > 0)
    {
        parseSettingLine(line);
        return;
    }
}

void GrblController::parseStatusReport(const String &line)
{
    // <Idle|WPos:0.000,0.000,0.000|FS:0,0>
    int pipe1 = line.indexOf('|');
    String stateStr = (pipe1 > 0) ? line.substring(1, pipe1) : line.substring(1, line.length() - 1);

    GrblState parsedState = status.state;
    if (stateStr == "Idle")
        parsedState = GrblState::Idle;
    else if (stateStr == "Run")
        parsedState = GrblState::Run;
    else if (stateStr.startsWith("Hold"))
        parsedState = GrblState::Hold;
    else if (stateStr == "Alarm")
        parsedState = GrblState::Alarm;
    else if (stateStr.startsWith("Door"))
        parsedState = GrblState::Door;
    else if (stateStr == "Check")
        parsedState = GrblState::Check;
    else if (stateStr == "Home")
        parsedState = GrblState::Home;
    else if (stateStr == "Sleep")
        parsedState = GrblState::Sleep;

    if (homingActive)
    {
        if (parsedState == GrblState::Home)
        {
            status.state = GrblState::Home;
        }
        else if ((millis() - homingStartedAt) > 600UL)
        {
            homingActive = false;
            status.state = parsedState;
        }
    }
    else
    {
        status.state = parsedState;
        if (parsedState != GrblState::Alarm)
            alarmResetRequired = false;
    }

    // Parse WCO first if present because MPos reports precede WCO on the same GRBL 1.1 status line
    int wcoIndex = line.indexOf("WCO:");
    if (wcoIndex >= 0)
    {
        int start = wcoIndex + 4;
        int end = line.indexOf('|', start);
        if (end < 0)
            end = line.indexOf('>', start);

        String wcoStr = line.substring(start, end);
        int c1 = wcoStr.indexOf(',');
        int c2 = wcoStr.indexOf(',', c1 + 1);
        if (c1 > 0 && c2 > c1)
        {
            wcoX = wcoStr.substring(0, c1).toFloat();
            wcoY = wcoStr.substring(c1 + 1, c2).toFloat();
            wcoZ = wcoStr.substring(c2 + 1).toFloat();
        }
    }

    int wposIndex = line.indexOf("WPos:");
    int mposIndex = line.indexOf("MPos:");
    int posIndex = (wposIndex >= 0) ? wposIndex : mposIndex;

    if (posIndex >= 0)
    {
        int start = posIndex + 5;
        int end = line.indexOf('|', start);
        if (end < 0)
            end = line.indexOf('>', start);

        String posStr = line.substring(start, end);
        int c1 = posStr.indexOf(',');
        int c2 = posStr.indexOf(',', c1 + 1);
        if (c1 > 0 && c2 > c1)
        {
            float px = posStr.substring(0, c1).toFloat();
            float py = posStr.substring(c1 + 1, c2).toFloat();
            float pz = posStr.substring(c2 + 1).toFloat();

            if (wposIndex >= 0)
            {
                status.x = px;
                status.y = py;
                status.z = pz;
                status.mx = px + wcoX;
                status.my = py + wcoY;
                status.mz = pz + wcoZ;
            }
            else
            {
                // MPos reports machine coordinates: convert to work coordinates (WPos = MPos - WCO)
                status.mx = px;
                status.my = py;
                status.mz = pz;
                status.x = px - wcoX;
                status.y = py - wcoY;
                status.z = pz - wcoZ;
            }
        }
    }

    int fsIndex = line.indexOf("FS:");

    if (fsIndex >= 0)
    {
        int start = fsIndex + 3;
        int comma = line.indexOf(',', start);
        int end = line.indexOf('|', comma);
        if (end < 0)
            end = line.indexOf('>', comma);

        status.feedRate = line.substring(start, comma).toFloat();
        status.spindleSpeed = line.substring(comma + 1, end).toFloat();
    }

    int ovIndex = line.indexOf("Ov:");
    if (ovIndex >= 0)
    {
        int start = ovIndex + 3;
        int end = line.indexOf('|', start);
        if (end < 0)
            end = line.indexOf('>', start);
        if (end > start)
        {
            String ovStr = line.substring(start, end);
            int c1 = ovStr.indexOf(',');
            int c2 = (c1 >= 0) ? ovStr.indexOf(',', c1 + 1) : -1;
            if (c1 > 0 && c2 > c1)
            {
                status.feedOverride = (uint8_t)constrain(ovStr.substring(0, c1).toInt(), 10, 200);
                status.rapidOverride = (uint8_t)constrain(ovStr.substring(c1 + 1, c2).toInt(), 25, 100);
                status.spindleOverride = (uint8_t)constrain(ovStr.substring(c2 + 1).toInt(), 10, 200);
            }
        }
    }
}

void GrblController::jog(char axis, float distance, float feedRate)
{
    String cmd = "$J=G91G21";
    cmd += axis;
    cmd += String(distance, 3);
    cmd += "F";
    cmd += String(feedRate, 0);

    if (simulated)
    {
        if (axis == 'X') { status.x += distance; status.mx += distance; }
        else if (axis == 'Y') { status.y += distance; status.my += distance; }
        else if (axis == 'Z') { status.z += distance; status.mz += distance; }

        status.state = GrblState::Run;
        simOkAt = millis() + SIM_MOVE_DELAY_MS;
        okFlag = false;
        return;
    }

    sendLine(cmd);
}

void GrblController::jogCancel()
{
    if (simulated)
    {
        status.state = GrblState::Idle;
        return;
    }
    sendRealtimeByte(0x85);
}

void GrblController::home()
{
    if (simulated)
    {
        status.x = 0;
        status.y = 0;
        status.z = 0;
        status.state = GrblState::Idle;
        okFlag = true;
        return;
    }

    sendLine("$H");
}

void GrblController::setWorkZero()
{
    if (simulated)
    {
        status.x = 0;
        status.y = 0;
        status.z = 0;
        okFlag = true;
        return;
    }

    sendLine("G10 L20 P1 X0 Y0 Z0");
}

void GrblController::setSpindlePower(float percent, bool clockwise)
{
    percent = constrain(percent, 0.0f, 100.0f);
    float maxSpeed = getMaxSpindleSpeed();
    float value = (percent / 100.0f) * maxSpeed;

    if (simulated)
    {
        status.spindleSpeed = value;
        okFlag = true;
        return;
    }

    if (percent <= 0.0f)
    {
        sendLine("M5");
    }
    else
    {
        String cmd = clockwise ? "M3 S" : "M4 S";
        cmd += String((int)value);
        sendLine(cmd);
    }
}

void GrblController::setWorkZeroAxis(char axis)
{
    String cmd = "G10 L20 P1 ";
    cmd += axis;
    cmd += "0";

    if (simulated)
    {
        if (axis == 'X')
            status.x = 0;
        else if (axis == 'Y')
            status.y = 0;
        else if (axis == 'Z')
            status.z = 0;

        okFlag = true;
        return;
    }

    sendLine(cmd);
}

void GrblController::goToWorkZeroXY()
{
    if (simulated)
    {
        status.x = 0;
        status.y = 0;
        okFlag = true;
        return;
    }

    sendLine("G90 G0 X0 Y0");
}

void GrblController::goToWorkZeroZ()
{
    if (simulated)
    {
        status.z = 0;
        okFlag = true;
        return;
    }

    sendLine("G90 G0 Z0");
}

void GrblController::probeZ(float maxDistance, float feedRate)
{
    String cmd = "G38.2 Z-" + String(maxDistance, 1) + " F" + String(feedRate, 0);

    if (simulated)
    {
        status.z = 0;
        status.state = GrblState::Run;
        simOkAt = millis() + SIM_MOVE_DELAY_MS;
        return;
    }

    sendLine(cmd);
}

void GrblController::requestSettings()
{
    settingsRequested = true;
    sendLine("$$");
}

GrblConnectionState GrblController::getConnectionState() const { return connectionState; }
bool GrblController::isSettingsLoaded() const { return settingsLoaded; }
const GrblSettings &GrblController::getSettings() const { return settings; }

void GrblController::markResponseReceived()
{
    hasReceivedAny = true;
    lastResponseAt = millis();

    if (connectionState == GrblConnectionState::Disconnected)
    {
        connectionState = GrblConnectionState::Connected;

        // Right when reconnecting/connecting for the first time, we request the full configuration
        if (!settingsRequested)
            requestSettings();
    }
}

void GrblController::parseSettingLine(const String &line)
{
    // Format: $100=80,000 (number=value)
    int equalsPos = line.indexOf('=');
    if (equalsPos < 2)
        return;

    int settingNumber = line.substring(1, equalsPos).toInt();
    if (settingNumber < 0 || settingNumber >= 133)
        return;

    settings.values[settingNumber] = line.substring(equalsPos + 1).toFloat();
    settings.present[settingNumber] = true;
}


void GrblController::setSetting(uint8_t index, float value)
{
    String cmd = "$" + String(index) + "=" + String(value, 3);

    if (simulated)
    {
        settings.values[index] = value;
        settings.present[index] = true;
        okFlag = true;
        return;
    }

    sendLine(cmd);
    // The "ok" returned by Grbl confirms the change; to reflect it immediately in the UI,
    // we also update locally - if Grbl rejects the value (out of range), an "error:" message would appear
    settings.values[index] = value;
    settings.present[index] = true;
}

void GrblController::logConsole(bool outgoing, const String& text)
{
    MutexGuard lock(consoleMutex);
    consoleHistory.push_back({ outgoing, text });

    if (consoleHistory.size() > MAX_CONSOLE_ENTRIES)
        consoleHistory.erase(consoleHistory.begin());

    consoleVersion++;
}

std::vector<ConsoleEntry> GrblController::getConsoleSnapshot() const
{
    MutexGuard lock(consoleMutex);
    return consoleHistory;
}

uint32_t GrblController::getConsoleVersion() const
{
    MutexGuard lock(consoleMutex);
    return consoleVersion;
}

void GrblController::sendRaw(const String& line)
{
    sendLine(line);
}

const char* grblStateToString(GrblState state)
{
    switch (state)
    {
        case GrblState::Idle:  return "IDLE";
        case GrblState::Run:   return "RUN";
        case GrblState::Hold:  return "HOLD";
        case GrblState::Alarm: return "ALARM";
        case GrblState::Door:  return "DOOR";
        case GrblState::Check: return "CHECK";
        case GrblState::Home:  return "HOME";
        case GrblState::Sleep: return "SLEEP";
        default:               return "---";
    }
}

void GrblController::unlock()
{
    sendLine("$X");
}

String GrblController::getFirmwareVersion() const { return firmwareVersion; }
