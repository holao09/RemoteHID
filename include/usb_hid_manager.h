#pragma once

#include <Arduino.h>
#include <vector>
#include "types.h"

struct WakeupResult {
    bool              wakeup_sent = false;
    bool              pc_awake    = false;
    uint32_t          waited_ms   = 0;
    String            method;
    String            message;
    UsbStatusSnapshot final_status;
};

class UsbHidManager {
public:
    void begin();
    void tick();
    UsbStatusSnapshot getStatus() const;
    bool isConnected() const;

    bool pressKeys(const std::vector<uint8_t>& keycodes);
    bool typeChar(char c);
    void releaseAll();
    void resetUsbController();
    WakeupResult remoteWakeup(uint32_t maxPollMs = 5000);
    WakeupResult sleepHost(uint32_t maxPollMs = 5000);
    WakeupResult reconnectUsb(uint32_t maxPollMs = 5000, bool force = false);

private:
    bool isHwSuspended() const;
    bool waitForConnected(uint32_t maxWaitMs) const;
    static void usbEventCallback(void* arg, esp_event_base_t event_base,
                                 int32_t event_id, void* event_data);
    volatile bool started_             = false;
    volatile bool everMounted_         = false;
    volatile bool suspended_           = false;
    volatile bool remoteWakeupEnabled_ = false;
    volatile const char* lastEvent_    = "NONE";

    // Post-wakeup recovery watcher (only active for a few seconds after explicit wakeup)
    volatile bool     postWakeWatch_      = false;
    uint32_t          postWakeUntilMs_    = 0;
    uint32_t          nextAutoResetAtMs_  = 0;
};
