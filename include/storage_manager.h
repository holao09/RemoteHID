#pragma once

#include <Arduino.h>
#include "types.h"

class StorageManager {
public:
    bool load(DeviceConfig& cfg);
    bool save(const DeviceConfig& cfg);
    void clearWifi();
    void factoryReset();

    static String generateApiKey();
};
