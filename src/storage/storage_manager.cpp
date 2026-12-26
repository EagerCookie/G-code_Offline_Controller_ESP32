#include "storage_manager.h"

#if ENABLE_CH376_USB
StorageManager::StorageManager(uint8_t sdCsPin, uint8_t usbCsPin, uint8_t usbIntPin)
    : sdDriver(sdCsPin), usbDriver(usbCsPin, usbIntPin)
{}
#else
StorageManager::StorageManager(uint8_t sdCsPin, uint8_t, uint8_t)
    : sdDriver(sdCsPin)
{}
#endif

void StorageManager::begin()
{
#if ENABLE_CH376_USB
    ch376Available = usbDriver.begin();
    delay(500);
#else
    ch376Available = false;
    usbAvailable = false;
#endif
    sdAvailable = sdDriver.begin();
}

void StorageManager::update()
{
    if (millis() - lastCheckAt < CHECK_INTERVAL_MS)
        return;

    lastCheckAt = millis();

    sdAvailable = sdDriver.isAvailable();
#if ENABLE_CH376_USB
    usbAvailable = usbDriver.isAvailable();
#endif
}

bool StorageManager::isSdAvailable() const { return sdAvailable; }
bool StorageManager::isUsbAvailable() const { return usbAvailable; }
bool StorageManager::Ch376Available() const { return ch376Available; }
IStorageDriver& StorageManager::getDriver(StorageSource source)
{
    return (source == StorageSource::SD) ? (IStorageDriver&)sdDriver : (IStorageDriver&)usbDriver;
}