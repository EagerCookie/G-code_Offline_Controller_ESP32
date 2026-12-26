#pragma once

#include <WebServer.h>
#include <SD.h>
#include "../machine/grbl_controller.h"
#include "../gcode/gcode_job_runner.h"
#include "../machine/framing_runner.h"
#include "../app/app_settings_manager.h"
#include "../gui/screens/home/home_screen.h"
#include "../storage/storage_manager.h"


class WebServerManager
{
public:
    WebServerManager(
        GrblController& grbl,
        GCodeJobRunner& jobRunner,
        FramingRunner& framingRunner,
        AppSettingsManager& appSettings,
        StorageManager& storageManager,
        HomeScreen& homeScreen);

    void begin();
    void update();

// The "select file" flow from the web needs the same
// analysis path that the app already uses (bounding box, etc.) - it's resolved via a callback to the app
    using FileSelectCallback = std::function<void(StorageSource, const String&)>;
    void setOnFileSelected(FileSelectCallback callback);

    using FramingCallback = std::function<bool(String&)>;
    void setOnFramingRequested(FramingCallback callback);

    using LedSettingsCallback = std::function<void(LedMode, uint8_t)>;
    void setOnLedSettingsChanged(LedSettingsCallback callback);

    using HostnameCallback = std::function<void(const String&)>;
    void setOnHostnameChanged(HostnameCallback callback);

    using LedPreviewCallback = std::function<void(const String&, uint8_t)>;
    void setOnLedPreviewChanged(LedPreviewCallback callback);

    using ToolRequestCallback = std::function<bool(bool apply, const String& mode, int8_t index, String& outJsonOrErr)>;
    void setOnToolRequested(ToolRequestCallback callback);

    // Kept by the application whenever a job is opened, including from the
    // physical display.  The browser uses it to open its 3D preview directly.
    void setActiveFile(StorageSource source, const String& path);
    bool isOtaInProgress() const { return otaInProgress; }

private:
    WebServer server;

    GrblController& grbl;
    GCodeJobRunner& jobRunner;
    FramingRunner& framingRunner;
    AppSettingsManager& appSettings;
    StorageManager& storage;
    HomeScreen& homeScreen;

    FileSelectCallback onFileSelected;
    FramingCallback onFramingRequested;
    LedSettingsCallback onLedSettingsChanged;
    HostnameCallback onHostnameChanged;
    LedPreviewCallback onLedPreviewChanged;
    ToolRequestCallback onToolRequested;
    StorageSource activeFileSource = StorageSource::SD;
    String activeFilePath;

    IStorageFile* uploadStorageFile = nullptr;
    bool otaInProgress = false;
    String otaError;

    void handleRoot();
    void handleSystemPage();
    void handleStats();
    void handleStatus();
    void handleFiles();
    void handleControl();
    void handleSelect();
    void handleUpload();
    void handleUploadData();
    void handleOtaStatus();
    void handleOtaComplete();
    void handleOtaUpload();
    void otaStart(size_t expectedSize, const String& filename, const String& target);
    void otaWrite(uint8_t* data, size_t len);
    void otaEnd();
    void otaAbort(const char* reason);
    bool isOtaAllowed(String& reason) const;
    void handleNotFound();
    void handleDelete();
    void handleRename();
    void handleCreateFolder();
    void handleJog();
    void handleJogFeed();
    void handleFramingFeed();
    void handleOverride();
    void handleLed();
    void handleHostname();
    void handleTool();
    bool parseFeedParam(float& outFeed);
    void handleHome();
    void handleUnlock();
    void handleReset();
    void handleRestart();
    void handleSetZero();
    void handleGoToZero();
    void handleProbeZ();
    void handleConsoleGet();
    void handleConsoleSend();
    void handlePreview();
    void handleFileDownload();
    void handleActiveFile();
    

    String buildFilesJson(const String& path);

    String buildFilesJson();

    StorageSource parseSource();
};
