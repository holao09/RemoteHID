#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "types.h"
#include "storage_manager.h"
#include "wifi_manager.h"
#include "usb_hid_manager.h"
#include "task_engine.h"

class ApiServer {
public:
    void begin(StorageManager* storage,
               DeviceConfig* config,
               WifiManager* wifi,
               UsbHidManager* hid,
               TaskEngine* engine);
    void handleClient();

private:
    static bool constantTimeEquals(const String& a, const String& b);
    void sendCorsHeaders();
    void sendJson(int code, const JsonDocument& doc);
    void sendError(int code, const String& msg);
    bool requireAuth();
    bool parseStepsArray(JsonArrayConst arr,
                         std::vector<ActionStep>& outSteps,
                         String& outError);

    // Setup Portal Handlers
    void handleRoot();
    void handleSetupInfo();
    void handleSetupScan();
    void handleSetupConnect();
    void handleNotFound();

    // Run Mode REST API v1 Handlers
    void handleStatus();
    void handleImmediate();
    void handleTaskStart();
    void handleTaskGet();
    void handleTaskPause();
    void handleTaskResume();
    void handleTaskStop();
    void handleHidReleaseAll();
    void handleHidWakeup();
    void handleHidSleep();
    void handleHidReconnect();
    void handleSystemReboot();
    void handleSystemResetWifi();
    void handleSystemRotateKey();

    WebServer       server_{80};
    StorageManager* storage_ = nullptr;
    DeviceConfig*   config_  = nullptr;
    WifiManager*    wifi_    = nullptr;
    UsbHidManager*  hid_     = nullptr;
    TaskEngine*     engine_  = nullptr;

    bool     pendingWifiReset_ = false;
    uint32_t wifiResetAtMs_    = 0;
};
