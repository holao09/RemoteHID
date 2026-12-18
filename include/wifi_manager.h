#pragma once

#include <Arduino.h>
#include <DNSServer.h>
#include "types.h"
#include "storage_manager.h"

class WifiManager {
public:
    void begin(StorageManager* storage, DeviceConfig* config);
    void update();

    DeviceMode getMode() const { return mode_; }
    String     getApSsid() const { return apSsid_; }
    String     getIpAddress() const;
    int32_t    getRssi() const;
    uint8_t    getRetryAttempt() const { return retryAttempt_; }

    void touchPortalActivity();
    void forceSetupMode(bool wipeWifiCredentials);
    void scheduleReboot(uint32_t delayMs = 2000);

    bool testAndSaveCredentials(const String& ssid,
                                const String& password,
                                const String& deviceName,
                                const String& apiKey,
                                String& outIp,
                                String& outError);

private:
    void enterConnecting();
    void startAttempt();
    void enterSetupAp();
    void enterRunMode();
    static String sanitizeHostname(const String& raw);

    StorageManager* storage_ = nullptr;
    DeviceConfig*   config_  = nullptr;
    DNSServer       dnsServer_;

    DeviceMode mode_              = DeviceMode::BOOT;
    String     apSsid_;
    bool       dnsRunning_        = false;
    bool       mdnsRunning_       = false;

    // Retry tracking
    uint8_t  retryAttempt_        = 0;
    bool     waitingBetweenTries_ = false;
    uint32_t stateTimestamp_      = 0;
    uint32_t lastPortalActivity_  = 0;

    // Deferred reboot
    bool     rebootPending_       = false;
    uint32_t rebootAtMs_          = 0;
};
