#include "App.h"

static constexpr uint8_t SIDEBAR_WIDTH = 60;
static constexpr int16_t HEADER_HEIGHT = 30;
static constexpr int16_t SCREEN_HEIGHT = 240;

static SidebarItem sidebarItemsBuffer[5];

static const SidebarItem *buildSidebarItems()
{
    sidebarItemsBuffer[0] = {IconId::Home, tr(StringId::Sidebar_Home)};
    sidebarItemsBuffer[1] = {IconId::Files, tr(StringId::Sidebar_Files)};
    sidebarItemsBuffer[2] = {IconId::Prepare, tr(StringId::Sidebar_Jog)};
    sidebarItemsBuffer[3] = {IconId::Tools, tr(StringId::Sidebar_Tools)};
    sidebarItemsBuffer[4] = {IconId::Settings, tr(StringId::Sidebar_Settings)};

    return sidebarItemsBuffer;
}
App::App()
    : display(displayDriver),
      touch(displayDriver),
      screenManager(
          Rect{0, 0, SIDEBAR_WIDTH, SCREEN_HEIGHT},
          buildSidebarItems(),
          5,
          Rect{SIDEBAR_WIDTH, 0, 320 - SIDEBAR_WIDTH, HEADER_HEIGHT}),
      confirmModal(Rect{0, 0, 320, 240}),
      loadingModal(Rect{0, 0, 320, 240}),
      infoModal(Rect{0, 0, 320, 240}),
      jobRunner(grblController),
      storageManager(SD_CS_PIN, CH376_CS_PIN, CH376_INT_PIN),
      homeScreen(grblController),
      filesScreen(storageManager),
      jogScreen(grblController, appSettings),
      toolsScreen(grblController),
      framingRunner(grblController),
      settingsScreen(wifiManager, grblController, appSettings, storageManager),
      statusLed(WS2812_PIN),
      screenSleep(display, appSettings),
      backlight(display),
      webServer(grblController, jobRunner, framingRunner, appSettings, storageManager, homeScreen),
      gcodeConsole(Rect{0, 0, 320, 240}, grblController)
{
    g_appSettings = &appSettings;
}

void App::begin()
{
    // Deselect all shared-bus SPI devices before initializing SD or display
#ifdef TFT_CS
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
#endif
#ifdef TOUCH_CS
    pinMode(TOUCH_CS, OUTPUT);
    digitalWrite(TOUCH_CS, HIGH);
#endif
    pinMode(SD_CS_PIN, OUTPUT);
    digitalWrite(SD_CS_PIN, HIGH);
    if (OTA_RESET_SENSE_PIN != 255)
        pinMode(OTA_RESET_SENSE_PIN, INPUT_PULLUP);

    grblController.begin(Serial2, 115200, GRBL_RX_PIN, GRBL_TX_PIN);
    // Initialize display first so TFT_RST resets the panel before SD shares VSPI
    display.begin();
    // Ensure backlight is ON before touch.begin(), which blocks on first-boot calibration
    display.setBacklightLevel(100);
    storageManager.begin();
    //grblController.beginSimulated();

    constexpr bool FORCE_TOUCH_CALIBRATION = false;
    bool touchOk = touch.begin(FORCE_TOUCH_CALIBRATION);


    screenManager.registerScreen(0, &homeScreen, tr(StringId::Sidebar_Home));
    screenManager.registerScreen(1, &filesScreen, tr(StringId::Sidebar_Files));
    screenManager.registerScreen(2, &jogScreen, tr(StringId::Sidebar_Jog));
    screenManager.registerScreen(3, &toolsScreen, tr(StringId::Sidebar_Tools));
    screenManager.registerScreen(4, &settingsScreen, tr(StringId::Sidebar_Settings));

    wifiManager.setHostname(appSettings.getHostname());
    wifiManager.begin();
    jobRecovery.begin();
    webServer.begin();
    
    if (appSettings.isJobRecoveryEnabled() && jobRecovery.hasPendingRecovery())
    {
        const RecoverySnapshot &snap = jobRecovery.getSnapshot();

        String message = tr(StringId::Work_Interrupted) +
                         String(snap.path) + tr(StringId::Work_Line) + String(snap.line) +
                         tr(StringId::Work_Of) + String(snap.totalLines) + tr(StringId::Work_Resume);

        confirmTarget = ConfirmModalTarget::JobRecovery;
        confirmModal.show(display, message);
    }

    homeScreen.setOnPlayPause([this]()
                              {
                                  if (framingRunner.isRunning())
                                  {
                                      if (framingRunner.isPaused())
                                          framingRunner.resume();
                                      else
                                          framingRunner.pause();
                                      return;
                                  }

                                  JobState state = jobRunner.getState();

                                  if (state == JobState::Running)
                                  {
                                      jobRunner.pause();
                                  }
                                  else if (state == JobState::Paused)
                                  {
                                      jobRunner.resume();
                                  }
                                  else
                                  {
                                      jobRunner.start();
                                      if (appSettings.isJobRecoveryEnabled())
                                          jobRecovery.startJob(pendingFilePath, homeScreen.getTotalLines());
                                  } });
    homeScreen.setOnStop([this]()
                         {
        bool handled = false;
        if (framingRunner.isRunning())
        {
            framingRunner.stop();
            handled = true;
        }
        JobState st = jobRunner.getState();
        if (st == JobState::Running || st == JobState::Paused)
        {
            jobRunner.stop();
            handled = true;
        }
        jobRecovery.clear();
        if (!handled && grblController.getConnectionState() == GrblConnectionState::Connected)
        {
            GrblState gs = grblController.getStatus().state;
            if (gs == GrblState::Run || gs == GrblState::Hold || gs == GrblState::Home || gs == GrblState::Door)
                grblController.softReset();
        } });

    homeScreen.setOnFraming([this]() {
        String errReason;
        if (!startFraming(errReason))
            infoModal.show(display, errReason);
    });

    filesScreen.setOnFileSelected([this](const String &path)
                                  {
        pendingFilePath = path;
        pendingSource = filesScreen.getCurrentSource();
        confirmTarget = ConfirmModalTarget::LoadFile;

        int lastSlash = path.lastIndexOf('/');
        String filename = (lastSlash >= 0) ? path.substring(lastSlash + 1) : path;

        confirmModal.show(display, tr(StringId::App_Open_File) + filename + "?"); });

    screenManager.setOnConsolePress([this]()
                                    { gcodeConsole.show(display); });

    settingsScreen.setOnBuzzerChanged([this](bool enabled)
                                      { buzzer.setEnabled(enabled); });

    settingsScreen.setOnLedBrightnessChanged([this](uint8_t percent)
                                             { statusLed.setMaxBrightness(percent); });

    settingsScreen.setOnLedModeChanged([this](LedMode mode)
                                       { statusLed.setMode(mode); });

    settingsScreen.setOnLanguageChanged([this]()
                                        {
        confirmTarget = ConfirmModalTarget::LanguageRestart;
        confirmModal.show(display, tr(StringId::App_Modal_Language)); });

    settingsScreen.setOnRestartRequested([this]()
                                         {
        confirmTarget = ConfirmModalTarget::LanguageRestart;
        confirmModal.show(display, tr(StringId::App_Modal_Language)); });

    confirmModal.setOnConfirm([this](){
        if (confirmTarget == ConfirmModalTarget::LoadFile)
        {
            loadingModal.show(tr(StringId::App_Loading_File));
            loadingModal.draw(display);

            IStorageDriver &driver = storageManager.getDriver(pendingSource);

            homeScreen.loadJob(driver, pendingFilePath, appSettings.isGcodePreviewEnabled(), appSettings.isFramingEnabled());
            if (jobRunner.load(driver, pendingFilePath, homeScreen.getTotalLines()))
                webServer.setActiveFile(pendingSource, pendingFilePath);

            loadingModal.hide();
            screenManager.switchToScreen(0);
            screenManager.redrawAll();
        }
        else if (confirmTarget == ConfirmModalTarget::LanguageRestart)
        {
            loadingModal.show(tr(StringId::App_Reset));
            loadingModal.draw(display);
            delay(1500);
            ESP.restart();
        }
        else if (confirmTarget == ConfirmModalTarget::JobRecovery)
        {
            const RecoverySnapshot &snap = jobRecovery.getSnapshot();

            loadingModal.show(tr(StringId::Work_Resuming));
            loadingModal.draw(display);

            // Mandatory Homing - I NEVER trust the saved position without actual physical reference
            grblController.home();

            // Explicitly reapply all modal state where commands like F/G90 are only sent once in the original file
            String setup = String("G") + (snap.metric ? "21" : "20") +
                        " G" + (snap.absoluteMode ? "90" : "91") +
                        " G" + String(snap.plane) +
                        " G" + String(snap.coordSystem);
            grblController.sendLine(setup);

            if (snap.feedRate > 0)
                grblController.sendLine("F" + String(snap.feedRate, 0));

            // Reposition FIRST, with the tool still OFF - rise to safe height, move XY, then lower to real Z.
            // WARNING: This assumes the part/material is still in the same physical position
            // as before the power outage - visually verify before confirming this step.
            float safeZ = appSettings.getSafeZHeight();

            grblController.sendLine("G90 G0 Z" + String(safeZ, 3));
            grblController.sendLine("G0 X" + String(snap.x, 3) + " Y" + String(snap.y, 3));
            grblController.sendLine("G1 Z" + String(snap.z, 3) + " F" + String(min(snap.feedRate, 300.0f), 0));

            
            bool isLaser = false;

            if (toolsScreen.getToolManager().getActiveIndex() >= 0)
            {
                ToolProfile tool = toolsScreen.getToolManager().getActiveTool();
                isLaser = (tool.type == ToolType::Laser);
            }

            if (snap.spindleState == 1)
                grblController.sendLine("M3 S" + String(snap.spindleSpeed, 0));
            else if (snap.spindleState == 2)
                grblController.sendLine("M4 S" + String(snap.spindleSpeed, 0));

            if ((snap.spindleState == 1 || snap.spindleState == 2) && isLaser && grblController.isLaserMode())
            {
                grblController.sendLine("G91 G1 X0 Y0 F1");
                grblController.sendLine("G90");
            }

            // and continue streaming the file from the saved line
            jobRunner.resumeFrom(storageManager.getDriver(StorageSource::SD), snap.path, snap.line, snap.totalLines);

            resumingJob = true;

            loadingModal.hide();
            screenManager.switchToScreen(0);
            screenManager.redrawAll();
        }
            else if (confirmTarget == ConfirmModalTarget::DeleteToolConfirm){
                if (pendingDeleteAction){
                    pendingDeleteAction();
                    pendingDeleteAction = nullptr;
                }

                screenManager.redrawAll();
            } 
        });

    confirmModal.setOnCancel([this](){ 
        if (confirmTarget == ConfirmModalTarget::JobRecovery)
            jobRecovery.clear();
        screenManager.redrawAll(); 
    });

    infoModal.setOnClose([this]() { redrawAllIncludingModals(); });

    toolsScreen.setOnRequestDeleteConfirm([this](std::function<void()> confirmAction)
                                          {
        pendingDeleteAction = confirmAction;
        confirmTarget = ConfirmModalTarget::DeleteToolConfirm;
        confirmModal.show(display, tr(StringId::Tool_Delete_Confirm)); });

    webServer.setOnFramingRequested([this](String& errorReason)
                                    { return startFraming(errorReason); });

    webServer.setOnLedSettingsChanged([this](LedMode mode, uint8_t brightness)
                                      {
        statusLed.setMode(mode);
        statusLed.setMaxBrightness(brightness); });

    webServer.setOnHostnameChanged([this](const String& hostname)
                                   { wifiManager.setHostname(hostname); });

    webServer.setOnLedPreviewChanged([this](const String& scen, uint8_t pct)
                                     {
        ledPreviewScenario = (scen.length() > 0) ? scen : "live";
        ledPreviewPercent = pct;
        if (ledPreviewScenario == "live")
        {
            ledPreviewUntil = 0;
        }
        else
        {
            ledPreviewUntil = millis() + 10000UL;
            if (ledPreviewScenario == "completed")
                statusLed.notifyJobCompleted();
        } });

    webServer.setOnToolRequested([this](bool apply, const String& mode, int8_t reqIdx, String& outJsonOrErr) -> bool
                                 {
        ToolProfileManager& tm = toolsScreen.getToolManager();
        const auto& profiles = tm.getProfiles();
        if (apply)
        {
            JobState js = jobRunner.getState();
            if (js == JobState::Running || js == JobState::Paused || framingRunner.isRunning())
            {
                outJsonOrErr = "Stop active job or framing before switching tool";
                return false;
            }
            if (grblController.getConnectionState() == GrblConnectionState::Connected)
            {
                GrblState gs = grblController.getStatus().state;
                if (gs != GrblState::Idle && gs != GrblState::Unknown)
                {
                    outJsonOrErr = "Machine must be IDLE to change tool ($32)";
                    return false;
                }
            }

            if (reqIdx >= 0 && reqIdx < (int8_t)profiles.size())
            {
                tm.setActiveIndex(reqIdx);
                bool wantLaser = (profiles[reqIdx].type == ToolType::Laser);
                if (grblController.isLaserMode() != wantLaser)
                    grblController.setSetting(32, wantLaser ? 1.0f : 0.0f);
                laserModeSynced = true;
            }
            else if (reqIdx == -1)
            {
                tm.setActiveIndex(-1);
            }
            else if (mode == "laser" || mode == "spindle")
            {
                bool wantLaser = (mode == "laser");
                if (grblController.isLaserMode() != wantLaser)
                    grblController.setSetting(32, wantLaser ? 1.0f : 0.0f);

                ToolType targetType = wantLaser ? ToolType::Laser : ToolType::Spindle;
                int8_t active = tm.getActiveIndex();
                if (active < 0 || active >= (int8_t)profiles.size() || profiles[active].type != targetType)
                {
                    int8_t found = -1;
                    for (size_t i = 0; i < profiles.size(); ++i)
                    {
                        if (profiles[i].type == targetType)
                        {
                            found = (int8_t)i;
                            break;
                        }
                    }
                    tm.setActiveIndex(found);
                }
                laserModeSynced = true;
            }
            else
            {
                outJsonOrErr = "Invalid tool mode or profile index";
                return false;
            }
        }

        String json = "{";
        json += "\"laserMode\":" + String(grblController.isLaserMode() ? "true" : "false") + ",";
        json += "\"activeIndex\":" + String((int)tm.getActiveIndex()) + ",";
        json += "\"profiles\":[";
        for (size_t i = 0; i < profiles.size(); ++i)
        {
            if (i > 0) json += ",";
            String escaped = profiles[i].name;
            escaped.replace("\\", "\\\\");
            escaped.replace("\"", "\\\"");
            json += "{\"index\":" + String(i) + ",\"name\":\"" + escaped + "\",\"type\":\"";
            json += (profiles[i].type == ToolType::Laser ? "laser" : "spindle");
            json += "\",\"diameter\":" + String(profiles[i].diameterMm, 1) + ",\"power\":" + String((int)profiles[i].defaultPower) + "}";
        }
        json += "]}";
        outJsonOrErr = json;
        return true; });

    webServer.setOnFileSelected([this](StorageSource source, const String &path)
                                {
        JobState state = jobRunner.getState();
        if (state == JobState::Running || state == JobState::Paused)
            return;

        pendingFilePath = path;
        pendingSource = source;

        loadingModal.show(tr(StringId::App_Loading_File));
        loadingModal.draw(display);

        IStorageDriver &driver = storageManager.getDriver(pendingSource);
        homeScreen.loadJob(driver, pendingFilePath, appSettings.isGcodePreviewEnabled(), appSettings.isFramingEnabled());
        if (jobRunner.load(driver, pendingFilePath, homeScreen.getTotalLines()))
            webServer.setActiveFile(pendingSource, pendingFilePath);

        loadingModal.hide();
        screenManager.switchToScreen(0);
        screenManager.redrawAll(); });
    
    screenManager.showInitialScreen(0);
    screenManager.setSdStatus(storageManager.isSdAvailable());
    screenManager.setWifiStatus(wifiManager.getMode() == WifiMode::Connected);
    screenManager.setUsbStatus(storageManager.isUsbAvailable());
    buzzer.begin();
    buzzer.setEnabled(appSettings.isBuzzerEnabled());
    statusLed.setMode(appSettings.getLedMode());
    statusLed.setMaxBrightness(appSettings.getLedBrightness());
    statusLed.begin();
    backlight.fadeTo(100, 2000);

    String designedByBootItem = String("Designed By Kosey ") + CONTROL_VERSION;
#if ENABLE_CH376_USB
    String usbStorageBootItem = String("Mounting USB Storage version 0x") + String(toupper(storageManager.getUsbChipVersion()), HEX) + "...";
#else
    String usbStorageBootItem = "USB Storage (CH376S) disabled";
#endif
    std::vector<BootItem> bootSequence = {
        {"Starting Kernel & GPIO Setup...", true},
        {usbStorageBootItem.c_str(), storageManager.Ch376Available()},
        {"Mounting SD Card Storage...", storageManager.isSdAvailable()},
        {"Connecting to GRBL Controller...", grblController.getConnectionState() == GrblConnectionState::Connected},
        {"Touch Status...", touchOk},
        {"Force Calibration of Touch Controller...", FORCE_TOUCH_CALIBRATION},
        {"Starting WiFi Manager...", wifiManager.getMode() == WifiMode::Connected || wifiManager.getMode() == WifiMode::AccessPoint || wifiManager.getMode() == WifiMode::Connecting},
        {"Starting Web Server...", true},
        {"Loading Settings...", true},
        {"Loading Tool Profiles...", true},
        {"Loading Job Recovery...", true},
        {"Loading GCode Engine...", true},
        {"Loading GUI...", true},
        {"Starting Main Loop...", true},
        {designedByBootItem.c_str(), true}
    };

    SplashScreen::show(display, buzzer, bootSequence, 5000, [this]() { backlight.update(); });
    display.clear(Theme::Background);

    screenManager.draw(display);
    xTaskCreatePinnedToCore(
        App::gcodeTaskWrapper,
        "GCodeEngine",
        8192, // Memory allocated to the task stack
        this, // Pass the current App instance
        10,   // HIGH priority
        &gcodeTaskHandle,
        0 // Explicitly assigned to CORE 0
    );
}

void App::update()
{
    TouchEvent event = touch.poll();
    backlight.update();
    screenSleep.update();
    buzzer.update();
    webServer.update();
    storageManager.update();
    if (screenSleep.handleTouch(event))
    {
        if (screenSleep.consumeRedrawRequest())
            redrawAllIncludingModals();
        return;
    }

    wifiManager.update();

    screenManager.setWifiStatus(wifiManager.getMode() == WifiMode::Connected);
    bool machineConnected = grblController.getConnectionState() == GrblConnectionState::Connected;
    GrblState currentGrblState = grblController.getStatus().state;
    screenManager.setMachineStatus(machineConnected);
    screenManager.setGrblState(currentGrblState, machineConnected);

    static bool wasAlarmState = false;
    bool isAlarmState = (machineConnected && currentGrblState == GrblState::Alarm) || (jobRunner.getState() == JobState::Error);
    if (isAlarmState && !wasAlarmState)
        buzzer.playAlarmTone();
    wasAlarmState = isAlarmState;

    float jobPercent = 0.0f;
    if (jobRunner.getTotalLines() > 0)
        jobPercent = (float)jobRunner.getCurrentLine() * 100.0f / (float)jobRunner.getTotalLines();
    else if (jobRunner.getFileSize() > 0)
        jobPercent = (float)jobRunner.getFilePosition() * 100.0f / (float)jobRunner.getFileSize();

    StatusLedState ledState;
    ledState.grblConnected = machineConnected;
    ledState.grblState = currentGrblState;
    ledState.jobState = jobRunner.getState();
    ledState.jobPercent = jobPercent;
    ledState.framingActive = framingRunner.isRunning();
    ledState.otaActive = webServer.isOtaInProgress();
    ledState.sdOk = storageManager.isSdAvailable();
    ledState.wifiConnected = (wifiManager.getMode() == WifiMode::Connected);
    ledState.wifiApMode = (wifiManager.getMode() == WifiMode::AccessPoint);
    ledState.wifiRssi = ledState.wifiConnected ? WiFi.RSSI() : -100;
    ledState.laserMode = grblController.isLaserMode();
    if (ledPreviewScenario != "live")
    {
        if (millis() >= ledPreviewUntil)
        {
            ledPreviewScenario = "live";
        }
        else if (!isAlarmState && !ledState.otaActive)
        {
            if (ledPreviewScenario == "idle")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Idle;
                ledState.jobState = JobState::Idle;
                ledState.framingActive = false;
            }
            else if (ledPreviewScenario == "running")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Run;
                ledState.jobState = JobState::Running;
                ledState.jobPercent = (float)ledPreviewPercent;
                ledState.framingActive = false;
            }
            else if (ledPreviewScenario == "paused")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Hold;
                ledState.jobState = JobState::Paused;
                ledState.jobPercent = (float)ledPreviewPercent;
                ledState.framingActive = false;
            }
            else if (ledPreviewScenario == "home")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Home;
                ledState.jobState = JobState::Idle;
                ledState.framingActive = false;
            }
            else if (ledPreviewScenario == "framing")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Run;
                ledState.jobState = JobState::Idle;
                ledState.framingActive = true;
            }
            else if (ledPreviewScenario == "completed")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Idle;
                ledState.jobState = JobState::Idle;
                ledState.framingActive = false;
            }
            else if (ledPreviewScenario == "alarm")
            {
                ledState.grblConnected = true;
                ledState.grblState = GrblState::Alarm;
            }
            else if (ledPreviewScenario == "ota")
            {
                ledState.otaActive = true;
            }
        }
    }
    statusLed.update(ledState);
    if (grblController.getConnectionState() != GrblConnectionState::Connected)
    {
        laserModeSynced = false; // If disconnected, we re-synchronize upon reconnection.
    }
    else if (!laserModeSynced && grblController.isSettingsLoaded())
    {
        // The machine's actual $$ settings are now in place: adjust $32 according to the active tool type.
        toolsScreen.syncLaserModeWithActiveTool();
        laserModeSynced = true;
    }
    static bool lastUsbState = storageManager.isUsbAvailable();
    static bool lastSdState = storageManager.isSdAvailable();
    bool currentUsbState = storageManager.isUsbAvailable();
    bool currentSdState = storageManager.isSdAvailable();
    if (currentUsbState != lastUsbState || currentSdState != lastSdState) {
        buzzer.beep();
        lastUsbState = currentUsbState;
        lastSdState = currentSdState;
    }

    screenManager.setUsbStatus(currentUsbState);
    screenManager.setSdStatus(currentSdState);
    
    homeScreen.updateMachineState(
        jobRunner.getState(),
        grblController.getStatus(),
        jobRunner.getCurrentLine(),
        jobRunner.getTotalLines(),
        jobRunner.getElapsedSeconds(),
        jobRunner.getFilePosition(),
        jobRunner.getFileSize(),
        framingRunner.isRunning(),
        framingRunner.isPaused()
    );

    if (jobRunner.getState() == JobState::Running && appSettings.isJobRecoveryEnabled())
    {
        const GCodeState &parserState = jobRunner.getParserState();

        uint8_t spindleStateValue = 0;
        if (parserState.spindle == SpindleState::ClockwiseOn)
            spindleStateValue = 1;
        else if (parserState.spindle == SpindleState::CounterClockwiseOn)
            spindleStateValue = 2;

        jobRecovery.updateProgress(jobRunner.getCurrentLine(), parserState, spindleStateValue);
    }

    JobState currentJobState = jobRunner.getState();

    if (currentJobState == JobState::Completed && lastJobState != JobState::Completed)
    {
        buzzer.playCompletionMelody();
        statusLed.notifyJobCompleted();

        String message = String(tr(StringId::Job_Completed_Title)) + "\n\n" +
                         homeScreen.getFilename() + "\n" +
                         tr(StringId::Job_Completed_Time) + formatElapsed(jobRunner.getElapsedSeconds()) + "\n" +
                         tr(StringId::Job_Completed_Lines) + String(jobRunner.getTotalLines());

        infoModal.show(display, message);

        jobRecovery.clear();
        int8_t activeTool = toolsScreen.getToolManager().getActiveIndex();
        if (activeTool >= 0)
            toolsScreen.getToolManager().addUsageSeconds(activeTool, jobRunner.getElapsedSeconds());
    }

    lastJobState = currentJobState;

    if (jobRunner.getState() == JobState::Completed)
        jobRecovery.clear();

    bool anyModalVisible =
        infoModal.isVisible() ||
        confirmModal.isVisible() ||
        loadingModal.isVisible() ||
        gcodeConsole.isVisible() ||
        settingsScreen.isKeyboardVisible() ||
        settingsScreen.isNumericPadVisible() ||
        settingsScreen.isEnumPickerVisible() ||
        toolsScreen.isKeyboardVisible() ||
        toolsScreen.isNumericPadVisible() ||
        jogScreen.isNumericPadVisible();

    bool wasConsoleVisible = gcodeConsole.isVisible();

    gcodeConsole.update();

    bool consumed = false;
    if(infoModal.isVisible()){
        consumed = infoModal.handleTouch(event);
    }
    else if (gcodeConsole.isVisible())
    {
        consumed = gcodeConsole.handleTouch(event);

        if (wasConsoleVisible && !gcodeConsole.isVisible())
            screenManager.redrawAll();
    }
    else if (confirmModal.isVisible())
        consumed = confirmModal.handleTouch(event);
    else if (loadingModal.isVisible())
        consumed = loadingModal.handleTouch(event);
    else if (settingsScreen.isKeyboardVisible())
    {
        consumed = settingsScreen.handleKeyboardTouch(event);
        if (!settingsScreen.isKeyboardVisible())
            screenManager.redrawAll();
    }
    else if (settingsScreen.isNumericPadVisible())
    {
        consumed = settingsScreen.handleNumericPadTouch(event);
        if (!settingsScreen.isNumericPadVisible())
            screenManager.redrawAll();
    }
    else if (settingsScreen.isEnumPickerVisible())
    {
        consumed = settingsScreen.handleEnumPickerTouch(event);
        if (!settingsScreen.isEnumPickerVisible())
            screenManager.redrawAll();
    }
    else if (toolsScreen.isKeyboardVisible())
    {
        consumed = toolsScreen.handleKeyboardTouch(event);
        if (!toolsScreen.isKeyboardVisible())
            screenManager.redrawAll();
    }
    else if (toolsScreen.isNumericPadVisible())
    {
        consumed = toolsScreen.handleNumericPadTouch(event);
        if (!toolsScreen.isNumericPadVisible())
            screenManager.redrawAll();
    }
    else if (jogScreen.isNumericPadVisible())
    {
        consumed = jogScreen.handleNumericPadTouch(event);
        if (!jogScreen.isNumericPadVisible())
            screenManager.redrawAll();
    }
    else
    {
        consumed = screenManager.handleTouch(event);
        screenManager.update();
    }

    if (event.type == TouchType::Pressed && consumed)
        buzzer.beep();
        
    if(!screenSleep.isSleeping()){
        if (!anyModalVisible)
            screenManager.draw(display);

        confirmModal.draw(display);
        loadingModal.draw(display);
        gcodeConsole.draw(display);
        infoModal.draw(display);

        if (settingsScreen.isKeyboardVisible())
            settingsScreen.drawKeyboard(display);
        if (settingsScreen.isNumericPadVisible())
            settingsScreen.drawNumericPad(display);
        if (settingsScreen.isEnumPickerVisible())
            settingsScreen.drawEnumPicker(display);
        if (toolsScreen.isKeyboardVisible())
            toolsScreen.drawKeyboard(display);
        if (toolsScreen.isNumericPadVisible())
            toolsScreen.drawNumericPad(display);
        if (jogScreen.isNumericPadVisible())
            jogScreen.drawNumericPad(display);
    }
}

void App::gcodeTaskWrapper(void *pvParameters)
{
    App *app = static_cast<App *>(pvParameters);
    for (;;)
    {
        app->updateGCodeEngine();
        // Mandatory minimum delay to avoid blocking the Core 0 Watchdog
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

void App::updateGCodeEngine()
{
    // CNC priority process (Core 0)
    jobRunner.update();
    framingRunner.update();
}

bool App::startFraming(String& errorReason)
{
    JobState jobState = jobRunner.getState();
    if (jobState == JobState::Running || jobState == JobState::Paused)
    {
        errorReason = "Stop active job before framing";
        return false;
    }

    if (framingRunner.isRunning())
    {
        errorReason = "Framing already running";
        return false;
    }

    if (grblController.getConnectionState() != GrblConnectionState::Connected)
    {
        errorReason = "GRBL not connected";
        return false;
    }

    if (grblController.getStatus().state == GrblState::Alarm)
    {
        errorReason = "GRBL in ALARM (unlock or home first)";
        return false;
    }

    if (!homeScreen.hasValidProjectBounds())
    {
        errorReason = tr(StringId::Modal_Framing_Error);
        return false;
    }

    float powerTool = 0.0f;
    if (toolsScreen.getToolManager().getActiveIndex() >= 0)
    {
        ToolProfile tool = toolsScreen.getToolManager().getActiveTool();
        if (tool.type == ToolType::Laser)
            powerTool = tool.defaultPower;
    }

    framingRunner.start(
        homeScreen.getProjectMinX(), homeScreen.getProjectMinY(),
        homeScreen.getProjectMaxX(), homeScreen.getProjectMaxY(),
        appSettings.getFramingFeedRate(), powerTool);
    return true;
}

void App::redrawAllIncludingModals()
{
    screenManager.redrawAll();

    confirmModal.requestRedraw();
    loadingModal.requestRedraw();
    infoModal.requestRedraw();
    gcodeConsole.requestRedraw();
    settingsScreen.requestModalsRedraw();
    toolsScreen.requestModalsRedraw();
    jogScreen.requestModalsRedraw();
}
