#include "storage_manager.h"
#include "config.h"

#include <Preferences.h>
#include <esp_system.h>

String StorageManager::generateApiKey() {
    static const char kHex[] = "0123456789abcdef";
    String key;
    key.reserve(24);
    for (int i = 0; i < 3; ++i) {
        uint32_t rnd = esp_random();
        for (int shift = 28; shift >= 0; shift -= 4) {
            key += kHex[(rnd >> shift) & 0x0F];
        }
    }
    return key;
}

bool StorageManager::load(DeviceConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) {
        // Namespace may not exist yet on first boot
        cfg.wifi_ssid     = "";
        cfg.wifi_password = "";
        cfg.device_name   = DEFAULT_DEVICE_NAME;
        cfg.api_key       = generateApiKey();
        cfg.configured    = false;
        save(cfg);
        return false;
    }

    cfg.wifi_ssid     = prefs.getString("ssid", "");
    cfg.wifi_password = prefs.getString("pass", "");
    cfg.device_name   = prefs.getString("name", DEFAULT_DEVICE_NAME);
    cfg.api_key       = prefs.getString("apikey", "");
    prefs.end();

    if (cfg.device_name.isEmpty()) {
        cfg.device_name = DEFAULT_DEVICE_NAME;
    }
    if (cfg.api_key.isEmpty()) {
        cfg.api_key = generateApiKey();
        save(cfg);
    }

    cfg.configured = !cfg.wifi_ssid.isEmpty();
    LOG_PRINTF("Loaded NVS config: configured=%d, ssid='%s', name='%s'",
               cfg.configured ? 1 : 0,
               cfg.wifi_ssid.c_str(),
               cfg.device_name.c_str());
    return cfg.configured;
}

bool StorageManager::save(const DeviceConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) {
        LOG_PRINTLN("ERROR: Failed to open NVS for writing");
        return false;
    }

    prefs.putString("ssid", cfg.wifi_ssid);
    prefs.putString("pass", cfg.wifi_password);
    prefs.putString("name", cfg.device_name.isEmpty() ? DEFAULT_DEVICE_NAME : cfg.device_name);
    prefs.putString("apikey", cfg.api_key.isEmpty() ? generateApiKey() : cfg.api_key);
    prefs.end();

    LOG_PRINTF("Saved NVS config: ssid='%s', name='%s'",
               cfg.wifi_ssid.c_str(), cfg.device_name.c_str());
    return true;
}

void StorageManager::clearWifi() {
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.remove("ssid");
        prefs.remove("pass");
        prefs.end();
        LOG_PRINTLN("Cleared Wi-Fi credentials from NVS");
    }
}

void StorageManager::factoryReset() {
    Preferences prefs;
    if (prefs.begin(NVS_NAMESPACE, false)) {
        prefs.clear();
        prefs.end();
        LOG_PRINTLN("Factory reset: cleared NVS namespace");
    }
}
