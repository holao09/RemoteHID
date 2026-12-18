#include "wifi_manager.h"
#include "config.h"

#include <WiFi.h>
#include <ESPmDNS.h>

String WifiManager::sanitizeHostname(const String& raw) {
    String out;
    for (size_t i = 0; i < raw.length() && out.length() < 32; ++i) {
        char c = raw.charAt(i);
        if (isalnum(static_cast<unsigned char>(c)) || c == '-') {
            out += static_cast<char>(tolower(static_cast<unsigned char>(c)));
        }
    }
    if (out.isEmpty()) {
        out = DEFAULT_DEVICE_NAME;
    }
    return out;
}

void WifiManager::begin(StorageManager* storage, DeviceConfig* config) {
    storage_ = storage;
    config_  = config;

    // Build unique AP SSID from MAC tail
    uint64_t mac = ESP.getEfuseMac();
    char suffix[5];
    snprintf(suffix, sizeof(suffix), "%04X", static_cast<uint16_t>((mac >> 32) & 0xFFFF));
    apSsid_ = String(DEFAULT_AP_PREFIX) + suffix;

    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);

    if (config_ && config_->configured && !config_->wifi_ssid.isEmpty()) {
        enterConnecting();
    } else {
        enterSetupAp();
    }
}

void WifiManager::enterConnecting() {
    if (dnsRunning_) {
        dnsServer_.stop();
        dnsRunning_ = false;
    }
    if (mdnsRunning_) {
        MDNS.end();
        mdnsRunning_ = false;
    }

    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);

    mode_                = DeviceMode::WIFI_CONNECTING;
    retryAttempt_        = 0;
    waitingBetweenTries_ = false;

    LOG_PRINTF("Entering WIFI_CONNECTING for SSID '%s' (max %u attempts)",
               config_->wifi_ssid.c_str(), WIFI_MAX_RETRIES);
    startAttempt();
}

void WifiManager::startAttempt() {
    retryAttempt_++;
    waitingBetweenTries_ = false;
    stateTimestamp_      = millis();

    WiFi.disconnect(false);
    String host = sanitizeHostname(config_->device_name);
    WiFi.setHostname(host.c_str());
    WiFi.begin(config_->wifi_ssid.c_str(), config_->wifi_password.c_str());

    LOG_PRINTF("Wi-Fi attempt %u/%u -> '%s'",
               retryAttempt_, WIFI_MAX_RETRIES, config_->wifi_ssid.c_str());
}

void WifiManager::enterSetupAp() {
    if (mdnsRunning_) {
        MDNS.end();
        mdnsRunning_ = false;
    }

    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSsid_.c_str(), DEFAULT_AP_PASSWORD);
    delay(100);

    IPAddress apIp = WiFi.softAPIP();
    dnsServer_.setErrorReplyCode(DNSReplyCode::NoError);
    dnsServer_.start(DNS_PORT, "*", apIp);
    dnsRunning_ = true;

    mode_               = DeviceMode::SETUP_AP;
    stateTimestamp_     = millis();
    lastPortalActivity_ = millis();

    LOG_PRINTF("Entered SETUP_AP mode: SSID='%s' PASS='%s' IP=%s",
               apSsid_.c_str(), DEFAULT_AP_PASSWORD, apIp.toString().c_str());
}

void WifiManager::enterRunMode() {
    if (dnsRunning_) {
        dnsServer_.stop();
        dnsRunning_ = false;
    }

    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);

    String host = sanitizeHostname(config_->device_name);
    if (MDNS.begin(host.c_str())) {
        MDNS.addService("http", "tcp", HTTP_SERVER_PORT);
        mdnsRunning_ = true;
        LOG_PRINTF("mDNS responder started: http://%s.local", host.c_str());
    }

    mode_           = DeviceMode::RUN;
    stateTimestamp_ = millis();

    LOG_PRINTF("Entered RUN mode! IP=%s, RSSI=%d dBm",
               WiFi.localIP().toString().c_str(), WiFi.RSSI());
}

void WifiManager::update() {
    uint32_t now = millis();

    if (rebootPending_ && static_cast<int32_t>(now - rebootAtMs_) >= 0) {
        LOG_PRINTLN("Executing scheduled reboot...");
        delay(50);
        ESP.restart();
    }

    if (mode_ == DeviceMode::SETUP_AP) {
        if (dnsRunning_) {
            dnsServer_.processNextRequest();
        }
        // Power-outage recovery: if saved credentials exist and nobody is using Setup AP
        // for AP_AUTO_RETRY_IDLE_MS (5 min), retry connecting to saved Wi-Fi.
        if (config_ && config_->configured && !config_->wifi_ssid.isEmpty() &&
            WiFi.softAPgetStationNum() == 0 &&
            (now - lastPortalActivity_) >= AP_AUTO_RETRY_IDLE_MS) {
            LOG_PRINTLN("Setup AP idle timeout reached -> retrying saved Wi-Fi credentials");
            enterConnecting();
        }
        return;
    }

    if (mode_ == DeviceMode::WIFI_CONNECTING) {
        wl_status_t status = WiFi.status();
        if (status == WL_CONNECTED) {
            enterRunMode();
            return;
        }

        if (waitingBetweenTries_) {
            if ((now - stateTimestamp_) >= WIFI_RETRY_DELAY_MS) {
                startAttempt();
            }
            return;
        }

        bool timedOut = (now - stateTimestamp_) >= WIFI_CONNECT_TIMEOUT_MS;
        bool hardFail = (status == WL_CONNECT_FAILED || status == WL_NO_SSID_AVAIL) &&
                        (now - stateTimestamp_) >= 4000;

        if (timedOut || hardFail) {
            LOG_PRINTF("Wi-Fi attempt %u/%u failed (status=%d)",
                       retryAttempt_, WIFI_MAX_RETRIES, static_cast<int>(status));
            WiFi.disconnect(false);
            if (retryAttempt_ >= WIFI_MAX_RETRIES) {
                LOG_PRINTLN("All 3 Wi-Fi attempts failed -> falling back to SETUP_AP");
                enterSetupAp();
            } else {
                waitingBetweenTries_ = true;
                stateTimestamp_      = now;
            }
        }
        return;
    }

    if (mode_ == DeviceMode::RUN) {
        if (WiFi.status() != WL_CONNECTED) {
            LOG_PRINTLN("Wi-Fi connection lost in RUN mode -> reconnecting (3 retries)...");
            enterConnecting();
        }
    }
}

String WifiManager::getIpAddress() const {
    if (mode_ == DeviceMode::SETUP_AP) {
        return WiFi.softAPIP().toString();
    }
    return WiFi.localIP().toString();
}

int32_t WifiManager::getRssi() const {
    if (mode_ == DeviceMode::RUN && WiFi.status() == WL_CONNECTED) {
        return WiFi.RSSI();
    }
    return 0;
}

void WifiManager::touchPortalActivity() {
    lastPortalActivity_ = millis();
}

void WifiManager::forceSetupMode(bool wipeWifiCredentials) {
    if (wipeWifiCredentials && storage_ && config_) {
        storage_->clearWifi();
        config_->wifi_ssid     = "";
        config_->wifi_password = "";
        config_->configured    = false;
    }
    enterSetupAp();
}

void WifiManager::scheduleReboot(uint32_t delayMs) {
    rebootPending_ = true;
    rebootAtMs_    = millis() + delayMs;
}

bool WifiManager::testAndSaveCredentials(const String& ssid,
                                         const String& password,
                                         const String& deviceName,
                                         const String& apiKey,
                                         String& outIp,
                                         String& outError) {
    touchPortalActivity();

    if (ssid.isEmpty()) {
        outError = "Tên mạng Wi-Fi (SSID) không được để trống";
        return false;
    }

    LOG_PRINTF("Testing new Wi-Fi credentials: SSID='%s'", ssid.c_str());
    WiFi.mode(WIFI_AP_STA);
    WiFi.disconnect(false);
    delay(100);

    String cleanHost = sanitizeHostname(deviceName.isEmpty() ? config_->device_name : deviceName);
    WiFi.setHostname(cleanHost.c_str());
    WiFi.begin(ssid.c_str(), password.c_str());

    uint32_t start = millis();
    wl_status_t st = WL_IDLE_STATUS;
    while ((millis() - start) < WIFI_CONNECT_TIMEOUT_MS) {
        if (dnsRunning_) {
            dnsServer_.processNextRequest();
        }
        st = WiFi.status();
        if (st == WL_CONNECTED) {
            break;
        }
        if ((st == WL_CONNECT_FAILED || st == WL_NO_SSID_AVAIL) &&
            (millis() - start) >= 4000) {
            break;
        }
        delay(50);
    }

    if (st != WL_CONNECTED) {
        WiFi.disconnect(false);
        if (st == WL_NO_SSID_AVAIL) {
            outError = "Không tìm thấy mạng Wi-Fi này";
        } else if (st == WL_CONNECT_FAILED) {
            outError = "Sai mật khẩu hoặc Router từ chối kết nối";
        } else {
            outError = "Hết thời gian kết nối (15 giây) — vui lòng kiểm tra lại mật khẩu hoặc sóng Wi-Fi";
        }
        LOG_PRINTF("Test Wi-Fi failed: %s (status=%d)", outError.c_str(), static_cast<int>(st));
        return false;
    }

    outIp = WiFi.localIP().toString();

    // Save to NVS
    config_->wifi_ssid     = ssid;
    config_->wifi_password = password;
    config_->device_name   = cleanHost;
    if (!apiKey.isEmpty()) {
        config_->api_key = apiKey;
    } else if (config_->api_key.isEmpty()) {
        config_->api_key = StorageManager::generateApiKey();
    }
    config_->configured = true;

    storage_->save(*config_);
    LOG_PRINTF("Test Wi-Fi succeeded! New IP=%s -> rebooting to RUN mode in 3s", outIp.c_str());
    scheduleReboot(3000);
    return true;
}
