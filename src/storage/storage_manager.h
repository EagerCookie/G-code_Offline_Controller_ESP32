#pragma once

#include "../../include/config.h"
#include "istorage_driver.h"
#include "sd_storage_driver.h"
#if ENABLE_CH376_USB
#include "usb_storage_driver.h"
#else
class DisabledUsbStorageDriver : public IStorageDriver
{
public:
    bool begin() override { return false; }
    bool isAvailable() override { return false; }
    std::vector<StorageEntry> listDir(const String&) override { return {}; }
    IStorageFile* openRead(const String&) override { return nullptr; }
    IStorageFile* openWrite(const String&) override { return nullptr; }
    bool remove(const String&) override { return false; }
    bool rename(const String&, const String&) override { return false; }
    bool mkdir(const String&) override { return false; }
    bool rmdir(const String&) override { return false; }
    uint64_t totalBytes() override { return 0; }
    uint64_t freeBytes() override { return 0; }
    const char* driverName() const override { return "USB"; }
};
#endif

enum class StorageSource { SD, USB };

class StorageManager
{
public:
    StorageManager(uint8_t sdCsPin, uint8_t usbCsPin, uint8_t usbIntPin);

    void begin();
    void update();

    bool isSdAvailable() const;
    bool isUsbAvailable() const;
    bool Ch376Available() const;
#if ENABLE_CH376_USB
    byte getUsbChipVersion() const { return usbDriver.getChipVersion(); }
#else
    byte getUsbChipVersion() const { return 0; }
#endif
    IStorageDriver& getDriver(StorageSource source);

private:
    SdStorageDriver sdDriver;
#if ENABLE_CH376_USB
    UsbStorageDriver usbDriver;
#else
    DisabledUsbStorageDriver usbDriver;
#endif

    bool sdAvailable = false;
    bool usbAvailable = false;
    bool ch376Available = false;
    unsigned long lastCheckAt = 0;
    static constexpr unsigned long CHECK_INTERVAL_MS = 1000;
};