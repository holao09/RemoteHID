#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "config.h"
#include "types.h"
#include "storage_manager.h"
#include "wifi_manager.h"
#include "usb_hid_manager.h"
#include "task_engine.h"
#include "api_server.h"
#include "sys_indicator.h"

static DeviceConfig   g_config;
static StorageManager g_storage;
static WifiManager    g_wifi;
static UsbHidManager  g_hid;
static TaskEngine     g_engine;
static ApiServer      g_api;
static SysIndicator   g_indicator;

static volatile bool g_factoryResetRequested = false;

// ============================================================================
// Core 0 Task: Wi-Fi State Machine, Captive Portal DNS, HTTP REST API Server
// ============================================================================
static void netWorkerTask(void* param) {
    (void)param;
    g_wifi.begin(&g_storage, &g_config);
    g_api.begin(&g_storage, &g_config, &g_wifi, &g_hid, &g_engine);

    for (;;) {
        if (g_factoryResetRequested) {
            g_factoryResetRequested = false;
            g_engine.stop();
            g_wifi.forceSetupMode(true);
        }

        g_wifi.update();
        g_api.handleClient();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void setup() {
    // 1. Initialize hardware LED & BOOT button
    g_indicator.begin();

    // 2. Initialize Native USB HID Keyboard (+ USBSerial in dev mode) BEFORE printing logs
    g_hid.begin();
#if REMOTEHID_DEBUG
    delay(300);
#endif
    LOG_PRINTF("Booting RemoteHID v%s (%s)", FW_VERSION, BOARD_NAME);

    // 3. Load configuration from NVS Flash
    g_storage.load(g_config);
    LOG_PRINTF("Static API Key : %s", STATIC_API_KEY);
    LOG_PRINTF("Random API Key : %s", g_config.api_key.c_str());

    // 4. Initialize non-blocking HID Task Engine
    g_engine.begin(&g_hid);

    // 5. Launch Network & API Server on Core 0
    xTaskCreatePinnedToCore(
        netWorkerTask,
        "NetApiTask",
        10240,
        nullptr,
        1,
        nullptr,
        0
    );
}

// ============================================================================
// Core 1 Loop: Real-time USB HID Task Engine, LED Indicator & BOOT Button
// ============================================================================
void loop() {
    g_hid.tick();
    g_engine.tick();

#if REMOTEHID_DEBUG
    if (USBSerial.available() > 0) {
        String cmd = USBSerial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();
        if (cmd.isEmpty() || cmd == "info" || cmd == "status" || cmd == "key") {
            UsbStatusSnapshot usb = g_hid.getStatus();
            LOG_PRINTF("=== RemoteHID Info ===");
            LOG_PRINTF("Mode    : %s", deviceModeToString(g_wifi.getMode()));
            LOG_PRINTF("SSID    : %s", g_config.wifi_ssid.c_str());
            LOG_PRINTF("IP      : %s", g_wifi.getIpAddress().c_str());
            LOG_PRINTF("mDNS    : http://%s.local", g_config.device_name.c_str());
            LOG_PRINTF("PC USB     : %s", usbStateToString(usb.state));
            LOG_PRINTF("Static Key : %s", STATIC_API_KEY);
            LOG_PRINTF("Random Key : %s", g_config.api_key.c_str());
            LOG_PRINTF("======================");
        } else if (cmd == "reboot") {
            LOG_PRINTLN("Serial command -> rebooting...");
            delay(50);
            ESP.restart();
        }
    }
#endif

    ButtonEvent evt = g_indicator.pollButton();
    if (evt == ButtonEvent::SHORT_PRESS) {
        LOG_PRINTLN("BOOT short press -> Emergency Stop & Release All");
        g_engine.stop();
        g_indicator.flashError(500);
    } else if (evt == ButtonEvent::FACTORY_RESET) {
        LOG_PRINTLN("BOOT 5s hold -> Factory Reset to SETUP_AP");
        g_engine.stop();
        g_indicator.flashError(1200);
        g_factoryResetRequested = true;
    }

    UsbStatusSnapshot  usb  = g_hid.getStatus();
    TaskStatusSnapshot task = g_engine.getStatus();
    g_indicator.update(g_wifi.getMode(), usb.state, task.state);

    vTaskDelay(pdMS_TO_TICKS(5));
}
