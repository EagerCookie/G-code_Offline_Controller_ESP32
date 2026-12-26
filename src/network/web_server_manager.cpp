#include "web_server_manager.h"
#include <esp_system.h>
#include "web_page.h"
#include "task_manager_page.h"
#include <pins.h>
#include <SPIFFS.h>
#include <Update.h>
#include <WiFi.h>

WebServerManager::WebServerManager(
    GrblController& grblController,
    GCodeJobRunner& runner,
    FramingRunner& framing,
    AppSettingsManager& settings,
    StorageManager& storageManager,
    HomeScreen& home)
    : server(80), grbl(grblController), jobRunner(runner), framingRunner(framing),
      appSettings(settings), storage(storageManager), homeScreen(home)
{}

void WebServerManager::setOnFileSelected(FileSelectCallback callback)
{
    onFileSelected = callback;
}

void WebServerManager::setOnFramingRequested(FramingCallback callback)
{
    onFramingRequested = callback;
}

void WebServerManager::setOnLedSettingsChanged(LedSettingsCallback callback)
{
    onLedSettingsChanged = callback;
}

void WebServerManager::setOnHostnameChanged(HostnameCallback callback)
{
    onHostnameChanged = callback;
}

void WebServerManager::setOnLedPreviewChanged(LedPreviewCallback callback)
{
    onLedPreviewChanged = callback;
}

void WebServerManager::setOnToolRequested(ToolRequestCallback callback)
{
    onToolRequested = callback;
}

void WebServerManager::setActiveFile(StorageSource source, const String& path)
{
    activeFileSource = source;
    activeFilePath = path;
}

void WebServerManager::begin()
{
    if (!SPIFFS.begin(false))
        Serial.println("SPIFFS: mount failed (upload the filesystem image)");

    server.serveStatic("/viewer.html", SPIFFS, "/viewer.html", "no-cache");
    server.serveStatic("/three-lite.js", SPIFFS, "/three-lite.js", "no-cache");

    server.on("/", HTTP_GET, [this]() { handleRoot(); });
    server.on("/system", HTTP_GET, [this]() { handleSystemPage(); });
    server.on("/api/stats", HTTP_GET, [this]() { handleStats(); });
    server.on("/api/status", HTTP_GET, [this]() { handleStatus(); });
    server.on("/api/files", HTTP_GET, [this]() { handleFiles(); });
    server.on("/api/control", HTTP_POST, [this]() { handleControl(); });
    server.on("/api/select", HTTP_POST, [this]() { handleSelect(); });
    server.on("/api/delete", HTTP_POST, [this]() { handleDelete(); });
    server.on("/api/rename", HTTP_POST, [this]() { handleRename(); });
    server.on("/api/mkdir", HTTP_POST, [this]() { handleCreateFolder(); });
    server.on("/api/jog", HTTP_POST, [this]() { handleJog(); });
    server.on("/api/jogfeed", HTTP_POST, [this]() { handleJogFeed(); });
    server.on("/api/framingfeed", HTTP_POST, [this]() { handleFramingFeed(); });
    server.on("/api/override", HTTP_POST, [this]() { handleOverride(); });
    server.on("/api/led", HTTP_GET, [this]() { handleLed(); });
    server.on("/api/led", HTTP_POST, [this]() { handleLed(); });
    server.on("/api/hostname", HTTP_GET, [this]() { handleHostname(); });
    server.on("/api/hostname", HTTP_POST, [this]() { handleHostname(); });
    server.on("/api/tool", HTTP_GET, [this]() { handleTool(); });
    server.on("/api/tool", HTTP_POST, [this]() { handleTool(); });
    server.on("/api/home", HTTP_POST, [this]() { handleHome(); });
    server.on("/api/unlock", HTTP_POST, [this]() { handleUnlock(); });
    server.on("/api/reset", HTTP_POST, [this]() { handleReset(); });
    server.on("/api/restart", HTTP_POST, [this]() { handleRestart(); });
    server.on("/api/setzero", HTTP_POST, [this]() { handleSetZero(); });
    server.on("/api/gotozero", HTTP_POST, [this]() { handleGoToZero(); });
    server.on("/api/probez", HTTP_POST, [this]() { handleProbeZ(); });
    server.on("/api/console", HTTP_GET, [this]() { handleConsoleGet(); });
    server.on("/api/console/send", HTTP_POST, [this]() { handleConsoleSend(); });
    server.on("/api/preview", HTTP_GET, [this]() { handlePreview(); });
    server.on("/api/file", HTTP_GET, [this]() { handleFileDownload(); });
    server.on("/api/active-file", HTTP_GET, [this]() { handleActiveFile(); });

    server.on("/api/upload", HTTP_POST,
        [this]() { handleUpload(); },      // is called when the upload is complete
        [this]() { handleUploadData(); }); // is called repeatedly as bytes arrive
    server.on("/api/ota/status", HTTP_GET, [this]() { handleOtaStatus(); });
    server.on("/api/ota", HTTP_POST,
        [this]() { handleOtaComplete(); },
        [this]() { handleOtaUpload(); });
    server.on("/api/ota/spiffs", HTTP_POST,
        [this]() { handleOtaComplete(); },
        [this]() { handleOtaUpload(); });

    server.onNotFound([this]() { handleNotFound(); });

    server.begin();
}

void WebServerManager::update()
{
    server.handleClient();
}

void WebServerManager::handleRoot()
{
    server.send_P(200, "text/html", WEB_PAGE_HTML);
}

void WebServerManager::handleSystemPage()
{
    server.send_P(200, "text/html", TASK_MANAGER_PAGE);
}

void WebServerManager::handleStats()
{
    uint32_t ramTotal = ESP.getHeapSize();
    uint32_t ramFree = ESP.getFreeHeap();
    uint32_t ramMinFree = ESP.getMinFreeHeap();
    uint32_t psramTotal = ESP.getPsramSize();
    uint32_t psramFree = ESP.getFreePsram();

    uint32_t cpuFreq = ESP.getCpuFreqMHz();
    uint32_t uptimeSecs = millis() / 1000;

    float temp = 0.0f;
#if defined(CONFIG_IDF_TARGET_ESP32)
    temp = temperatureRead();
#endif

    size_t spiffsTotal = SPIFFS.totalBytes();
    size_t spiffsUsed = SPIFFS.usedBytes();

    String mac = WiFi.macAddress();
    String ip = WiFi.localIP().toString();
    int32_t rssi = WiFi.RSSI();
    String modeStr = (WiFi.getMode() == WIFI_AP) ? "AP Mode" : "WiFi STA";

    // Recolección de tareas FreeRTOS
    UBaseType_t taskCount = uxTaskGetNumberOfTasks();
    TaskStatus_t* taskStatusArray = (TaskStatus_t*)pvPortMalloc(taskCount * sizeof(TaskStatus_t));

    String tasksJson = "[";
    if (taskStatusArray != NULL)
    {
        taskCount = uxTaskGetSystemState(taskStatusArray, taskCount, NULL);
        for (UBaseType_t i = 0; i < taskCount; i++)
        {
            tasksJson += "{";
            tasksJson += "\"name\":\"" + String(taskStatusArray[i].pcTaskName) + "\",";
            String stateStr;
            switch (taskStatusArray[i].eCurrentState)
            {
                case eRunning:   stateStr = "Running";   break;
                case eReady:     stateStr = "Ready";     break;
                case eBlocked:   stateStr = "Blocked";   break;
                case eSuspended: stateStr = "Suspended"; break;
                default:         stateStr = "Deleted";   break;
            }
            tasksJson += "\"state\":\"" + stateStr + "\",";
            tasksJson += "\"priority\":" + String(taskStatusArray[i].uxCurrentPriority) + ",";
            tasksJson += "\"stack_high_watermark\":" + String(taskStatusArray[i].usStackHighWaterMark) + ",";
            tasksJson += "\"core\":" + String(taskStatusArray[i].xCoreID);
            tasksJson += "}";
            if (i < taskCount - 1) tasksJson += ",";
        }
        vPortFree(taskStatusArray);
    }
    tasksJson += "]";

    String json = "{";
    json += "\"ram\":{\"total\":" + String(ramTotal) + ",\"free\":" + String(ramFree) + ",\"min_free\":" + String(ramMinFree) + "},";
    json += "\"psram\":{\"total\":" + String(psramTotal) + ",\"free\":" + String(psramFree) + "},";
    json += "\"spiffs\":{\"total\":" + String(spiffsTotal) + ",\"used\":" + String(spiffsUsed) + "},";
    json += "\"hardware\":{\"cpu_freq\":" + String(cpuFreq) + ",\"uptime\":" + String(uptimeSecs) + ",\"temp\":" + String(temp) + ",\"reset_reason\":" + String((int)esp_reset_reason()) + "},";
    json += "\"network\":{";
    json += "\"mode\":\"" + modeStr + "\",";
    json += "\"hostname\":\"" + appSettings.getHostname() + "\",";
    json += "\"ip\":\"" + ip + "\",";
    json += "\"mac\":\"" + mac + "\",";
    json += "\"rssi\":" + String(rssi);
    json += "},";
    json += "\"tasks\":" + tasksJson;
    json += "}";

    server.send(200, "application/json", json);
}

void WebServerManager::handleStatus()
{
    const GrblStatus& status = grbl.getStatus();
    JobState state = jobRunner.getState();

    uint32_t line = jobRunner.getCurrentLine();
    uint32_t total = jobRunner.getTotalLines();
    float percent = (total > 0) ? ((float)line * 100.0f / (float)total) : 0.0f;

    const char* stateStr = "READY";
    switch (state)
    {
        case JobState::Running:   stateStr = "RUNNING"; break;
        case JobState::Paused:    stateStr = "PAUSED"; break;
        case JobState::Completed: stateStr = "COMPLETED"; break;
        case JobState::Error:     stateStr = "ERROR"; break;
        default: break;
    }

    const bool framingActive = framingRunner.isRunning();
    const bool framingPaused = framingRunner.isPaused();
    const bool framingStopping = framingRunner.isStopping();
    if (framingActive && state != JobState::Running && state != JobState::Paused)
    {
        if (framingStopping) stateStr = "STOPPING";
        else if (framingPaused) stateStr = "PAUSED";
        else stateStr = "FRAMING";
    }

    bool machineConnected = (grbl.getConnectionState() == GrblConnectionState::Connected);
    const char* grblStateStr = machineConnected ? grblStateToString(status.state) : "OFFLINE";

    const bool apOnly = (WiFi.getMode() == WIFI_AP);
    const char* wifiModeStr = apOnly ? "AP" : (WiFi.status() == WL_CONNECTED ? "STA" : "OFF");
    int32_t wifiRssi = apOnly ? 0 : WiFi.RSSI();

    String json = "{";
    json += "\"state\":\"" + String(stateStr) + "\",";
    json += "\"grblState\":\"" + String(grblStateStr) + "\",";
    json += "\"filename\":\"" + homeScreen.getFilename() + "\",";
    json += "\"line\":" + String(line) + ",";
    json += "\"totalLines\":" + String(total) + ",";
    json += "\"percent\":" + String((int)percent) + ",";
    json += "\"x\":\"" + String(status.x, 3) + "\",";
    json += "\"y\":\"" + String(status.y, 3) + "\",";
    json += "\"z\":\"" + String(status.z, 3) + "\",";
    json += "\"mx\":\"" + String(status.mx, 3) + "\",";
    json += "\"my\":\"" + String(status.my, 3) + "\",";
    json += "\"mz\":\"" + String(status.mz, 3) + "\",";
    json += "\"feed\":\"" + String((int)status.feedRate) + "\",";
    json += "\"bedX\":" + String(grbl.getMaxTravelX(), 1) + ",";
    json += "\"bedY\":" + String(grbl.getMaxTravelY(), 1) + ",";
    json += "\"bedZ\":" + String(grbl.getMaxTravelZ(), 1) + ",";
    json += "\"jogFeed\":" + String((int)roundf(appSettings.getJogFeedRate())) + ",";
    json += "\"framingFeed\":" + String((int)roundf(appSettings.getFramingFeedRate())) + ",";
    json += "\"ovFeed\":" + String(status.feedOverride) + ",";
    json += "\"ovRapid\":" + String(status.rapidOverride) + ",";
    json += "\"ovSpindle\":" + String(status.spindleOverride) + ",";
    json += "\"ledMode\":" + String((int)appSettings.getLedMode()) + ",";
    json += "\"ledBrightness\":" + String(appSettings.getLedBrightness()) + ",";
    json += "\"laserMode\":" + String(grbl.isLaserMode() ? "true" : "false") + ",";
    json += "\"framing\":" + String(framingActive ? "true" : "false") + ",";
    json += "\"framingPaused\":" + String(framingPaused ? "true" : "false") + ",";
    json += "\"sdOk\":" + String(storage.isSdAvailable() ? "true" : "false") + ",";
    json += "\"usbOk\":" + String(storage.isUsbAvailable() ? "true" : "false") + ",";
    json += "\"machineOk\":" + String(machineConnected ? "true" : "false") + ",";
    json += "\"wifiMode\":\"" + String(wifiModeStr) + "\",";
    json += "\"wifiRssi\":" + String(wifiRssi) + ",";
    json += "\"hostname\":\"" + appSettings.getHostname() + "\"";
    json += "}";

    server.send(200, "application/json", json);
}

String WebServerManager::buildFilesJson(const String& path)
{
    String json = "{\"path\":\"" + path + "\",\"entries\":[";

    File dir = SD.open(path);

    if (!dir || !dir.isDirectory())
    {
        json += "]}";
        return json;
    }

    File file = dir.openNextFile();
    bool first = true;

    while (file)
    {
        String name = file.name();
        bool isDir = file.isDirectory();

        bool include = isDir;

        if (!isDir)
        {
            String lower = name;
            lower.toLowerCase();
            include = lower.endsWith(".nc") || lower.endsWith(".gcode") || lower.endsWith(".gco") ||
                      lower.endsWith(".ngc") || lower.endsWith(".tap") || lower.endsWith(".cnc") ||
                      lower.endsWith(".gc") || lower.endsWith(".g");
        }

        if (include)
        {
            if (!first) json += ",";
            json += "{\"name\":\"" + name + "\",\"isDir\":" + (isDir ? "true" : "false") + "}";
            first = false;
        }

        file = dir.openNextFile();
    }

    dir.close();
    json += "]}";
    return json;
}

void WebServerManager::handleFiles()
{
    String path = server.hasArg("path") ? server.arg("path") : "/";
    IStorageDriver& driver = storage.getDriver(parseSource());

    String json = "{\"path\":\"" + path + "\",\"entries\":[";

    if (driver.isAvailable())
    {
        auto entries = driver.listDir(path);
        bool first = true;

        for (auto& e : entries)
        {
            bool include = e.isDirectory;

            if (!e.isDirectory)
            {
                String lower = e.name;
                lower.toLowerCase();
                include = lower.endsWith(".nc") || lower.endsWith(".gcode") || lower.endsWith(".gco") ||
                          lower.endsWith(".ngc") || lower.endsWith(".tap") || lower.endsWith(".cnc") ||
                          lower.endsWith(".gc") || lower.endsWith(".g");
            }

            if (include)
            {
                if (!first) json += ",";
                json += "{\"name\":\"" + e.name + "\",\"isDir\":" + (e.isDirectory ? "true" : "false") + "}";
                first = false;
            }
        }
    }

    json += "]}";
    server.send(200, "application/json", json);
}

void WebServerManager::handleControl()
{
    String action = server.arg("action");

    if (action == "playpause")
    {
        if (framingRunner.isRunning())
        {
            if (framingRunner.isPaused())
                framingRunner.resume();
            else
                framingRunner.pause();
        }
        else
        {
            JobState state = jobRunner.getState();

            if (state == JobState::Running)
                jobRunner.pause();
            else if (state == JobState::Paused)
                jobRunner.resume();
            else
                jobRunner.start();
        }
    }
    else if (action == "stop")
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
        if (!handled && grbl.getConnectionState() == GrblConnectionState::Connected)
        {
            GrblState gs = grbl.getStatus().state;
            if (gs == GrblState::Run || gs == GrblState::Hold || gs == GrblState::Home || gs == GrblState::Door)
                grbl.softReset();
        }
    }
    else if (action == "framing")
    {
        if (!onFramingRequested)
        {
            server.send(500, "text/plain", "Framing handler unavailable");
            return;
        }
        String errReason;
        if (!onFramingRequested(errReason))
        {
            server.send(409, "text/plain", errReason);
            return;
        }
    }

    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleSelect()
{
    JobState state = jobRunner.getState();
    if (state == JobState::Running || state == JobState::Paused)
    {
        server.send(409, "text/plain", "Stop active job before loading another file");
        return;
    }

    String path = server.arg("path");

    if (path.length() == 0)
    {
        server.send(400, "text/plain", "path required");
        return;
    }

    if (onFileSelected)
        onFileSelected(parseSource(), path);

    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleUploadData()
{
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START)
    {
        String targetDir = server.hasArg("path") ? server.arg("path") : "/";
        if (!targetDir.endsWith("/")) targetDir += "/";

        String fullPath = targetDir + upload.filename;

        IStorageDriver& driver = storage.getDriver(parseSource());
        uploadStorageFile = driver.openWrite(fullPath); 
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (uploadStorageFile)
            uploadStorageFile->write(upload.buf, upload.currentSize);
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (uploadStorageFile)
        {
            uploadStorageFile->close();
            delete uploadStorageFile;
            uploadStorageFile = nullptr;
        }
    }
}

void WebServerManager::handleUpload()
{
    server.send(200, "text/plain", "ok");
}

bool WebServerManager::isOtaAllowed(String& reason) const
{
    JobState jobState = jobRunner.getState();
    if (jobState == JobState::Running || jobState == JobState::Paused)
    {
        reason = "Stop the active G-code job before updating firmware";
        return false;
    }

    if (framingRunner.isRunning())
    {
        reason = "Framing is active";
        return false;
    }

    if (grbl.getConnectionState() == GrblConnectionState::Connected)
    {
        GrblState st = grbl.getStatus().state;
        if (st == GrblState::Run || st == GrblState::Home)
        {
            reason = "CNC machine is currently moving";
            return false;
        }
    }

#if OTA_REQUIRE_RESET_PIN
    if (OTA_RESET_SENSE_PIN != 255 && digitalRead(OTA_RESET_SENSE_PIN) != OTA_RESET_ACTIVE_LEVEL)
    {
        reason = "Hardware safety interlock active (GRBL RESET not asserted)";
        return false;
    }
#endif

    reason = "Safe to update";
    return true;
}

void WebServerManager::handleOtaStatus()
{
    String reason;
    bool allowed = isOtaAllowed(reason);
    reason.replace("\\", "\\\\");
    reason.replace("\"", "\\\"");

    String json = String("{\"allowed\":") + (allowed ? "true" : "false") +
                  ",\"reason\":\"" + reason + "\"";
    if (OTA_RESET_SENSE_PIN != 255)
    {
        bool resetAsserted = (digitalRead(OTA_RESET_SENSE_PIN) == OTA_RESET_ACTIVE_LEVEL);
        json += String(",\"resetPin\":") + String(OTA_RESET_SENSE_PIN) +
                ",\"resetLow\":" + (resetAsserted ? "true" : "false") +
                ",\"resetEnforced\":" + (OTA_REQUIRE_RESET_PIN ? "true" : "false");
    }
    json += "}";
    server.send(200, "application/json", json);
}

void WebServerManager::otaStart(size_t expectedSize, const String& filename, const String& target)
{
    otaInProgress = false;
    otaError = "";

    String safetyReason;
    if (!isOtaAllowed(safetyReason))
    {
        otaError = safetyReason;
        Serial.printf("[OTA] Rejected: %s\n", otaError.c_str());
        return;
    }

    String lowerName = filename;
    lowerName.toLowerCase();
    if (!lowerName.endsWith(".bin"))
    {
        otaError = "Select a compiled .bin file";
        return;
    }

    if (Update.isRunning())
        Update.abort();

    int cmd = (target == "spiffs") ? U_SPIFFS : U_FLASH;
    if (cmd == U_SPIFFS)
        SPIFFS.end();

    size_t beginSize = (expectedSize > 0) ? expectedSize : UPDATE_SIZE_UNKNOWN;
    Serial.printf("[OTA] Start target=%s size=%u file=%s\n", target.c_str(), (unsigned)expectedSize, filename.c_str());

    if (!Update.begin(beginSize, cmd))
    {
        otaError = Update.errorString();
        Serial.printf("[OTA] Update.begin failed: %s\n", otaError.c_str());
        if (cmd == U_SPIFFS)
            SPIFFS.begin(false);
        return;
    }

#ifndef UPDATE_NOCRYPT
    Update.setCryptMode(U_AES_DECRYPT_NONE);
#endif

    otaInProgress = true;
}

void WebServerManager::otaWrite(uint8_t* data, size_t len)
{
    if (!otaInProgress || otaError.length() > 0 || len == 0)
        return;

    if (Update.write(data, len) != len)
    {
        otaError = Update.errorString();
        Serial.printf("[OTA] Update.write failed: %s\n", otaError.c_str());
        Update.abort();
        otaInProgress = false;
    }
    yield();
}

void WebServerManager::otaEnd()
{
    if (otaInProgress && otaError.length() == 0)
    {
        if (!Update.end(true))
        {
            otaError = Update.errorString();
            Serial.printf("[OTA] Update.end failed: %s\n", otaError.c_str());
        }
        else
        {
            Serial.println("[OTA] Update.end OK");
        }
    }
    otaInProgress = false;
}

void WebServerManager::otaAbort(const char* reason)
{
    if (otaInProgress)
        Update.abort();
    otaInProgress = false;
    otaError = reason;
    Serial.printf("[OTA] Aborted: %s\n", reason);
}

void WebServerManager::handleOtaUpload()
{
    String target = (server.uri() == "/api/ota/spiffs" ||
                     (server.hasArg("target") && server.arg("target") == "spiffs"))
                        ? "spiffs"
                        : "flash";

    if (server.hasRaw())
    {
        HTTPRaw& raw = server.raw();
        if (raw.status == RAW_START)
        {
            String defaultName = (target == "spiffs") ? "spiffs.bin" : "firmware.bin";
            String name = server.hasArg("name") ? server.arg("name") : defaultName;
            otaStart(server.clientContentLength(), name, target);
        }
        else if (raw.status == RAW_WRITE)
        {
            otaWrite(raw.buf, raw.currentSize);
        }
        else if (raw.status == RAW_END)
        {
            otaEnd();
        }
        else if (raw.status == RAW_ABORTED)
        {
            otaAbort("OTA raw upload aborted");
        }
        return;
    }

    if (server.hasUpload())
    {
        HTTPUpload& upload = server.upload();
        if (upload.status == UPLOAD_FILE_START)
        {
            otaStart(0, upload.filename, target);
        }
        else if (upload.status == UPLOAD_FILE_WRITE)
        {
            otaWrite(upload.buf, upload.currentSize);
        }
        else if (upload.status == UPLOAD_FILE_END)
        {
            otaEnd();
        }
        else if (upload.status == UPLOAD_FILE_ABORTED)
        {
            otaAbort("OTA upload aborted");
        }
    }
}

void WebServerManager::handleOtaComplete()
{
    if (otaError.length() > 0 || Update.hasError())
    {
        String msg = otaError.length() > 0 ? otaError : String(Update.errorString());
        server.send(409, "text/plain", msg);
        return;
    }

    server.send(200, "text/plain", "Update OK, rebooting...");
    server.client().flush();
    delay(500);
    ESP.restart();
}

void WebServerManager::handleNotFound()
{
    server.send(404, "text/plain", "No encontrado");
}

void WebServerManager::handleDelete()
{
    String path = server.arg("path");
    if (path.length() == 0) { server.send(400, "text/plain", "path requerido"); return; }

    IStorageDriver& driver = storage.getDriver(parseSource());

    // I need to know if it's a folder or a file - listDir of the parent, or try removing it first.
    // I simplify: we try remove(); if it fails, we try rmdir()
    bool ok = driver.remove(path);
    if (!ok) ok = driver.rmdir(path);

    server.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "error");
}

void WebServerManager::handleRename()
{
    String oldPath = server.arg("path");
    String newName = server.arg("newName");

    if (oldPath.length() == 0 || newName.length() == 0)
    {
        server.send(400, "text/plain", "parametros requeridos");
        return;
    }

    int lastSlash = oldPath.lastIndexOf('/');
    String parentDir = (lastSlash > 0) ? oldPath.substring(0, lastSlash) : "";
    String newPath = parentDir + "/" + newName;

    IStorageDriver& driver = storage.getDriver(parseSource());
    bool ok = driver.rename(oldPath, newPath);

    server.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "error");
}

void WebServerManager::handleCreateFolder()
{
    String path = server.arg("path");
    if (path.length() == 0) { server.send(400, "text/plain", "path requerido"); return; }

    IStorageDriver& driver = storage.getDriver(parseSource());
    bool ok = driver.mkdir(path);

    server.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "error");
}

void WebServerManager::handleJog()
{
    String axisStr = server.arg("axis");
    float distance = server.arg("distance").toFloat();

    if (axisStr.length() != 1)
    {
        server.send(400, "text/plain", "axis invalido");
        return;
    }

    grbl.jog(axisStr[0], distance, appSettings.getJogFeedRate());
    server.send(200, "text/plain", "ok");
}

bool WebServerManager::parseFeedParam(float& outFeed)
{
    float feed = server.arg("feed").toFloat();
    if (feed < 1.0f || feed > 50000.0f)
    {
        server.send(400, "text/plain", "Feed rate must be between 1 and 50000 mm/min");
        return false;
    }
    outFeed = feed;
    return true;
}

void WebServerManager::handleJogFeed()
{
    float feed = 0.0f;
    if (!parseFeedParam(feed))
        return;

    appSettings.setJogFeedRate(feed);
    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleFramingFeed()
{
    float feed = 0.0f;
    if (!parseFeedParam(feed))
        return;

    appSettings.setFramingFeedRate(feed);
    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleOverride()
{
    if (grbl.getConnectionState() != GrblConnectionState::Connected)
    {
        server.send(409, "text/plain", "GRBL not connected");
        return;
    }

    String type = server.arg("type");
    String val = server.arg("value");

    if (type == "feed")
    {
        if (val == "reset" || val == "100") grbl.feedOverrideReset();
        else if (val == "10" || val == "+10") grbl.feedOverrideDelta(10);
        else if (val == "-10") grbl.feedOverrideDelta(-10);
        else if (val == "1" || val == "+1") grbl.feedOverrideDelta(1);
        else if (val == "-1") grbl.feedOverrideDelta(-1);
        else { server.send(400, "text/plain", "Invalid feed override value"); return; }
    }
    else if (type == "rapid")
    {
        int pct = val.toInt();
        if (pct == 25 || pct == 50 || pct == 100)
            grbl.setRapidOverride((uint8_t)pct);
        else { server.send(400, "text/plain", "Rapid override must be 25, 50, or 100"); return; }
    }
    else if (type == "spindle")
    {
        if (val == "reset" || val == "100") grbl.spindleOverrideReset();
        else if (val == "10" || val == "+10") grbl.spindleOverrideDelta(10);
        else if (val == "-10") grbl.spindleOverrideDelta(-10);
        else if (val == "1" || val == "+1") grbl.spindleOverrideDelta(1);
        else if (val == "-1") grbl.spindleOverrideDelta(-1);
        else { server.send(400, "text/plain", "Invalid spindle override value"); return; }
    }
    else
    {
        server.send(400, "text/plain", "Invalid override type");
        return;
    }

    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleLed()
{
    if (server.method() == HTTP_POST)
    {
        if (server.hasArg("mode"))
        {
            int m = constrain(server.arg("mode").toInt(), 0, (int)LedMode::WorkLight);
            appSettings.setLedMode((LedMode)m);
        }
        if (server.hasArg("brightness"))
        {
            int b = constrain(server.arg("brightness").toInt(), 0, 100);
            appSettings.setLedBrightness((uint8_t)b);
        }
        if (onLedSettingsChanged)
            onLedSettingsChanged(appSettings.getLedMode(), appSettings.getLedBrightness());
        if (server.hasArg("preview") && onLedPreviewChanged)
        {
            uint8_t pct = server.hasArg("percent") ? (uint8_t)constrain(server.arg("percent").toInt(), 0, 100) : 65;
            onLedPreviewChanged(server.arg("preview"), pct);
        }
    }

    String json = "{\"mode\":" + String((int)appSettings.getLedMode()) +
                  ",\"brightness\":" + String(appSettings.getLedBrightness()) + "}";
    server.send(200, "application/json", json);
}

void WebServerManager::handleTool()
{
    if (!onToolRequested)
    {
        server.send(500, "text/plain", "Tool handler unavailable");
        return;
    }

    const bool apply = (server.method() == HTTP_POST);
    String mode = server.hasArg("mode") ? server.arg("mode") : "";
    int8_t idx = server.hasArg("index") ? (int8_t)server.arg("index").toInt() : -2;
    String out;
    if (!onToolRequested(apply, mode, idx, out))
    {
        server.send(409, "text/plain", out);
        return;
    }
    server.send(200, "application/json", out);
}

void WebServerManager::handleHostname()
{
    if (server.method() == HTTP_POST)
    {
        if (!server.hasArg("hostname"))
        {
            server.send(400, "text/plain", "hostname required");
            return;
        }
        appSettings.setHostname(server.arg("hostname"));
        if (onHostnameChanged)
            onHostnameChanged(appSettings.getHostname());
    }

    String mdns = appSettings.getHostname();
    mdns.toLowerCase();
    String json = "{\"hostname\":\"" + appSettings.getHostname() + "\",\"mdns\":\"" + mdns + ".local\"}";
    server.send(200, "application/json", json);
}

void WebServerManager::handleHome()
{
    grbl.home();
    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleUnlock()
{
    if (jobRunner.getState() == JobState::Running || framingRunner.isRunning())
    {
        server.send(409, "text/plain", "Cannot unlock while a job is running");
        return;
    }

    grbl.unlock();
    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleReset()
{
    bool handled = false;
    if (framingRunner.isRunning())
    {
        framingRunner.stop();
        handled = true;
    }
    if (jobRunner.getState() == JobState::Running || jobRunner.getState() == JobState::Paused)
    {
        jobRunner.stop();
        handled = true;
    }
    if (!handled)
        grbl.softReset();

    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleRestart()
{
    server.send(200, "text/plain", "restarting");
    delay(200);
    ESP.restart();
}

void WebServerManager::handleSetZero()
{
    String axisStr = server.arg("axis");
    axisStr.trim();
    axisStr.toUpperCase();

    if (axisStr == "ALL")
    {
        grbl.setWorkZero();
        server.send(200, "text/plain", "ok");
        return;
    }

    if (axisStr.length() == 1 && (axisStr[0] == 'X' || axisStr[0] == 'Y' || axisStr[0] == 'Z'))
    {
        grbl.setWorkZeroAxis(axisStr[0]);
        server.send(200, "text/plain", "ok");
        return;
    }

    server.send(400, "text/plain", "Invalid axis (expected X, Y, Z, or ALL)");
}

void WebServerManager::handleGoToZero()
{
    if (jobRunner.getState() == JobState::Running || framingRunner.isRunning())
    {
        server.send(409, "text/plain", "Cannot move while job is running");
        return;
    }

    String axisStr = server.hasArg("axis") ? server.arg("axis") : "XY";
    if (axisStr == "Z")
        grbl.goToWorkZeroZ();
    else
        grbl.goToWorkZeroXY();

    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleProbeZ()
{
    grbl.probeZ(15.0f, 100.0f);
    server.send(200, "text/plain", "ok");
}

void WebServerManager::handleConsoleGet()
{
    const std::vector<ConsoleEntry> history = grbl.getConsoleSnapshot();

    String json = "{\"version\":" + String(grbl.getConsoleVersion()) + ",\"entries\":[";
    bool first = true;

    for (auto& entry : history)
    {
        if (!first) json += ",";

        String escaped = entry.text;
        escaped.replace("\\", "\\\\");
        escaped.replace("\"", "\\\"");

        json += "{\"out\":" + String(entry.isOutgoing ? "true" : "false") + ",\"text\":\"" + escaped + "\"}";
        first = false;
    }

    json += "]}";
    server.send(200, "application/json", json);
}

void WebServerManager::handleConsoleSend()
{
    String command = server.arg("command");

    if (command.length() == 0)
    {
        server.send(400, "text/plain", "command requerido");
        return;
    }

    // Basic security: avoid sending commands while an automated job is running -
    // Sending manual G-code in the middle of a stream can desynchronize the Grbl buffer
    if (jobRunner.getState() == JobState::Running || framingRunner.isRunning())
    {
        server.send(409, "text/plain", "No se puede enviar mientras hay un trabajo corriendo");
        return;
    }

    grbl.sendRaw(command);
    server.send(200, "text/plain", "ok");
}

StorageSource WebServerManager::parseSource()
{
    String s = server.hasArg("source") ? server.arg("source") : "sd";
    return (s == "usb") ? StorageSource::USB : StorageSource::SD;
}

void WebServerManager::handlePreview()
{
    const GCodePoint* points = homeScreen.getPreviewPoints();
    uint16_t count = homeScreen.getPreviewPointCount();

    String json = "{";
    json += "\"minX\":" + String(homeScreen.getProjectMinX(), 3) + ",";
    json += "\"minY\":" + String(homeScreen.getProjectMinY(), 3) + ",";
    json += "\"maxX\":" + String(homeScreen.getProjectMaxX(), 3) + ",";
    json += "\"maxY\":" + String(homeScreen.getProjectMaxY(), 3) + ",";
    json += "\"points\":[";

    for (uint16_t i = 0; i < count; i++)
    {
        if (i > 0) json += ",";
        json += "[" + String(points[i].x, 3) + "," + String(points[i].y, 3) + "]";
    }

    json += "]}";
    server.send(200, "application/json", json);
}

void WebServerManager::handleFileDownload()
{
    String name = server.arg("name");
    StorageSource source = parseSource();

    // The viewer accepts a self-describing path such as /sd/job.nc or
    // /usb/job.nc, while retaining source=sd|usb for callers that use the
    // regular storage paths.
    if (name.startsWith("/sd/"))
    {
        source = StorageSource::SD;
        name = name.substring(3);
    }
    else if (name.startsWith("/usb/"))
    {
        source = StorageSource::USB;
        name = name.substring(4);
    }

    if (name.length() == 0 || !name.startsWith("/") || name.indexOf("..") >= 0)
    {
        server.send(400, "text/plain", "ruta invalida");
        return;
    }

    IStorageDriver& driver = storage.getDriver(source);
    if (!driver.isAvailable())
    {
        server.send(503, "text/plain", "medio no disponible");
        return;
    }

    IStorageFile* file = driver.openRead(name);
    if (!file || !file->isValid())
    {
        if (file) delete file;
        server.send(404, "text/plain", "archivo no encontrado");
        return;
    }

    // Chunked transfer keeps the ESP32 memory usage bounded. The extra header
    // lets the browser calculate percentage progress even without a HTTP
    // Content-Length header.
    server.sendHeader("X-File-Size", String(file->size()));
    server.setContentLength(CONTENT_LENGTH_UNKNOWN);
    server.send(200, "text/plain; charset=utf-8", "");

    uint8_t buffer[512];
    while (file->available())
    {
        size_t count = file->read(buffer, sizeof(buffer));
        if (count == 0)
            break;
        server.sendContent((const char*)buffer, count);
        yield();
    }

    file->close();
    delete file;
}

void WebServerManager::handleActiveFile()
{
    if (activeFilePath.length() == 0)
    {
        server.send(404, "application/json", "{\"error\":\"no hay trabajo cargado\"}");
        return;
    }

    String path = activeFilePath;
    path.replace("\\", "\\\\");
    path.replace("\"", "\\\"");
    const char* source = activeFileSource == StorageSource::USB ? "usb" : "sd";
    server.send(200, "application/json", String("{\"source\":\"") + source +
        "\",\"path\":\"" + path + "\"}");
}
