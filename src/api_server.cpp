#include "api_server.h"
#include "config.h"
#include "web_pages.h"

#include <WiFi.h>
#include <algorithm>

void ApiServer::begin(StorageManager* storage,
                      DeviceConfig* config,
                      WifiManager* wifi,
                      UsbHidManager* hid,
                      TaskEngine* engine) {
    storage_ = storage;
    config_  = config;
    wifi_    = wifi;
    hid_     = hid;
    engine_  = engine;

    const char* headerKeys[] = {"X-API-Key", "Authorization"};
    server_.collectHeaders(headerKeys, 2);

    // Root & Setup Portal
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/setup/info", HTTP_GET, [this]() { handleSetupInfo(); });
    server_.on("/setup/scan", HTTP_GET, [this]() { handleSetupScan(); });
    server_.on("/setup/connect", HTTP_POST, [this]() { handleSetupConnect(); });

    // REST API v1
    server_.on("/api/v1/status", HTTP_GET, [this]() { handleStatus(); });
    server_.on("/api/v1/cmd/immediate", HTTP_POST, [this]() { handleImmediate(); });
    server_.on("/api/v1/task/start", HTTP_POST, [this]() { handleTaskStart(); });
    server_.on("/api/v1/task", HTTP_GET, [this]() { handleTaskGet(); });
    server_.on("/api/v1/task/pause", HTTP_POST, [this]() { handleTaskPause(); });
    server_.on("/api/v1/task/resume", HTTP_POST, [this]() { handleTaskResume(); });
    server_.on("/api/v1/task/stop", HTTP_POST, [this]() { handleTaskStop(); });
    server_.on("/api/v1/hid/release-all", HTTP_POST, [this]() { handleHidReleaseAll(); });
    server_.on("/api/v1/hid/wakeup", HTTP_POST, [this]() { handleHidWakeup(); });
    server_.on("/api/v1/hid/sleep", HTTP_POST, [this]() { handleHidSleep(); });
    server_.on("/api/v1/hid/reconnect", HTTP_POST, [this]() { handleHidReconnect(); });
    server_.on("/api/v1/system/reboot", HTTP_POST, [this]() { handleSystemReboot(); });
    server_.on("/api/v1/system/reset-wifi", HTTP_POST, [this]() { handleSystemResetWifi(); });
    server_.on("/api/v1/system/rotate-key", HTTP_POST, [this]() { handleSystemRotateKey(); });

    // CORS Preflight & Captive Portal catch-all
    server_.onNotFound([this]() { handleNotFound(); });

    server_.begin();
    LOG_PRINTF("HTTP Server started on port %u", HTTP_SERVER_PORT);
}

void ApiServer::handleClient() {
    server_.handleClient();

    if (pendingWifiReset_ && static_cast<int32_t>(millis() - wifiResetAtMs_) >= 0) {
        pendingWifiReset_ = false;
        engine_->stop();
        wifi_->forceSetupMode(true);
    }
}

void ApiServer::sendCorsHeaders() {
    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server_.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-API-Key, Authorization");
}

void ApiServer::sendJson(int code, const JsonDocument& doc) {
    sendCorsHeaders();
    String body;
    serializeJson(doc, body);
    server_.send(code, "application/json; charset=utf-8", body);
}

void ApiServer::sendError(int code, const String& msg) {
    JsonDocument doc;
    doc["ok"]    = false;
    doc["error"] = msg;
    sendJson(code, doc);
}

bool ApiServer::constantTimeEquals(const String& a, const String& b) {
    if (a.isEmpty() || a.length() != b.length()) {
        return false;
    }
    uint8_t diff = 0;
    for (size_t i = 0; i < a.length(); ++i) {
        diff |= static_cast<uint8_t>(a.charAt(i) ^ b.charAt(i));
    }
    return diff == 0;
}

bool ApiServer::requireAuth() {
    String provided = server_.header("X-API-Key");
    if (provided.isEmpty()) {
        String auth = server_.header("Authorization");
        if (auth.startsWith("Bearer ")) {
            provided = auth.substring(7);
        }
    }
    provided.trim();

    String staticKey(STATIC_API_KEY);
    bool matchStatic = constantTimeEquals(provided, staticKey);
    bool matchRandom = (config_ != nullptr) && constantTimeEquals(provided, config_->api_key);

    if (!matchStatic && !matchRandom) {
        sendError(401, "Unauthorized: invalid or missing X-API-Key");
        return false;
    }
    return true;
}

bool ApiServer::parseStepsArray(JsonArrayConst arr,
                                std::vector<ActionStep>& outSteps,
                                String& outError) {
    outSteps.clear();
    if (arr.isNull() || arr.size() == 0) {
        outError = "Trường 'steps' phải là mảng có ít nhất 1 phần tử";
        return false;
    }
    outSteps.reserve(arr.size());

    size_t idx = 0;
    for (JsonVariantConst item : arr) {
        if (!item.is<JsonObjectConst>()) {
            outError = "Bước #" + String(idx) + " phải là đối tượng JSON";
            return false;
        }
        JsonObjectConst obj = item.as<JsonObjectConst>();
        String typeStr = obj["type"] | "";
        typeStr.toLowerCase();

        ActionStep step;
        if (typeStr == "text") {
            step.type         = StepType::TEXT;
            step.text         = obj["value"] | "";
            step.delay_min_ms = obj["char_delay_min_ms"] | DEFAULT_CHAR_DELAY_MIN;
            step.delay_max_ms = obj["char_delay_max_ms"] | DEFAULT_CHAR_DELAY_MAX;
            if (step.delay_max_ms < step.delay_min_ms) {
                step.delay_max_ms = step.delay_min_ms;
            }
        } else if (typeStr == "key") {
            step.type    = StepType::KEY;
            step.hold_ms = obj["hold_ms"] | DEFAULT_KEY_HOLD_MS;
            if (obj["keys"].is<JsonArrayConst>()) {
                for (JsonVariantConst k : obj["keys"].as<JsonArrayConst>()) {
                    if (k.is<const char*>()) {
                        step.keys.push_back(String(k.as<const char*>()));
                    }
                }
            } else if (obj["key"].is<const char*>()) {
                step.keys.push_back(String(obj["key"].as<const char*>()));
            }
        } else if (typeStr == "delay") {
            step.type = StepType::DELAY;
            if (!obj["ms"].isNull()) {
                uint32_t ms       = obj["ms"] | 0U;
                step.delay_min_ms = ms;
                step.delay_max_ms = ms;
            } else {
                step.delay_min_ms = obj["min_ms"] | 100U;
                step.delay_max_ms = obj["max_ms"] | step.delay_min_ms;
                if (step.delay_max_ms < step.delay_min_ms) {
                    step.delay_max_ms = step.delay_min_ms;
                }
            }
        } else {
            outError = "Bước #" + String(idx) + ": loại 'type' không hợp lệ ('text', 'key', hoặc 'delay')";
            return false;
        }

        outSteps.push_back(step);
        idx++;
    }
    return true;
}

// ============================================================================
// Setup Portal & Root Handlers
// ============================================================================
void ApiServer::handleRoot() {
    if (wifi_->getMode() == DeviceMode::SETUP_AP) {
        wifi_->touchPortalActivity();
        server_.send_P(200, "text/html; charset=utf-8", SETUP_HTML);
    } else {
        server_.send_P(200, "text/html; charset=utf-8", DASHBOARD_HTML);
    }
}

void ApiServer::handleSetupInfo() {
    if (wifi_->getMode() != DeviceMode::SETUP_AP) {
        sendError(403, "Chỉ khả dụng trong chế độ cài đặt SETUP_AP");
        return;
    }
    wifi_->touchPortalActivity();
    JsonDocument doc;
    doc["ap_ssid"]        = wifi_->getApSsid();
    doc["device_name"]    = config_->device_name;
    doc["api_key"]        = config_->api_key;
    doc["static_api_key"] = STATIC_API_KEY;
    sendJson(200, doc);
}

void ApiServer::handleSetupScan() {
    if (wifi_->getMode() != DeviceMode::SETUP_AP) {
        sendError(403, "Chỉ khả dụng trong chế độ cài đặt SETUP_AP");
        return;
    }
    wifi_->touchPortalActivity();

    int n = WiFi.scanNetworks(false, false);
    struct NetInfo {
        String  ssid;
        int32_t rssi;
        bool    secure;
    };
    std::vector<NetInfo> nets;

    for (int i = 0; i < n; ++i) {
        String ssid = WiFi.SSID(i);
        if (ssid.isEmpty()) {
            continue;
        }
        int32_t rssi  = WiFi.RSSI(i);
        bool    sec   = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        bool    found = false;
        for (auto& existing : nets) {
            if (existing.ssid == ssid) {
                if (rssi > existing.rssi) {
                    existing.rssi   = rssi;
                    existing.secure = sec;
                }
                found = true;
                break;
            }
        }
        if (!found) {
            nets.push_back({ssid, rssi, sec});
        }
    }
    WiFi.scanDelete();

    std::sort(nets.begin(), nets.end(), [](const NetInfo& a, const NetInfo& b) {
        return a.rssi > b.rssi;
    });

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto& net : nets) {
        JsonObject o = arr.add<JsonObject>();
        o["ssid"]    = net.ssid;
        o["rssi"]    = net.rssi;
        o["secure"]  = net.secure;
    }
    sendJson(200, doc);
}

void ApiServer::handleSetupConnect() {
    if (wifi_->getMode() != DeviceMode::SETUP_AP) {
        sendError(403, "Chỉ khả dụng trong chế độ cài đặt SETUP_AP");
        return;
    }
    wifi_->touchPortalActivity();

    JsonDocument req;
    DeserializationError err = deserializeJson(req, server_.arg("plain"));
    if (err) {
        sendError(400, "Dữ liệu JSON không hợp lệ");
        return;
    }

    String ssid       = req["ssid"] | "";
    String password   = req["password"] | "";
    String deviceName = req["device_name"] | "";
    String apiKey     = req["api_key"] | "";
    ssid.trim();
    deviceName.trim();
    apiKey.trim();

    String newIp, errMsg;
    bool ok = wifi_->testAndSaveCredentials(ssid, password, deviceName, apiKey, newIp, errMsg);
    if (!ok) {
        sendError(400, errMsg);
        return;
    }

    JsonDocument res;
    res["ok"]             = true;
    res["ip"]             = newIp;
    res["mdns"]           = config_->device_name + ".local";
    res["api_key"]        = config_->api_key;
    res["static_api_key"] = STATIC_API_KEY;
    sendJson(200, res);
}

void ApiServer::handleNotFound() {
    if (server_.method() == HTTP_OPTIONS) {
        sendCorsHeaders();
        server_.send(204);
        return;
    }
    if (wifi_->getMode() == DeviceMode::SETUP_AP) {
        wifi_->touchPortalActivity();
        server_.sendHeader("Location", "http://" + wifi_->getIpAddress() + "/", true);
        server_.send(302, "text/plain", "");
        return;
    }
    sendError(404, "Endpoint not found");
}

// ============================================================================
// Run Mode REST API v1 Handlers
// ============================================================================
void ApiServer::handleStatus() {
    if (!requireAuth()) return;

    UsbStatusSnapshot  usb  = hid_->getStatus();
    TaskStatusSnapshot task = engine_->getStatus();

    JsonDocument doc;
    JsonObject dev = doc["device"].to<JsonObject>();
    dev["name"]            = config_->device_name;
    dev["board"]           = BOARD_NAME;
    dev["fw_version"]      = FW_VERSION;
    dev["mode"]            = deviceModeToString(wifi_->getMode());
    dev["uptime_sec"]      = millis() / 1000;
    dev["free_heap_bytes"] = ESP.getFreeHeap();

    JsonObject net = doc["network"].to<JsonObject>();
    net["ssid"] = config_->wifi_ssid;
    net["ip"]   = wifi_->getIpAddress();
    net["mdns"] = config_->device_name + ".local";
    net["rssi"] = wifi_->getRssi();

    JsonObject pc = doc["pc_connection"].to<JsonObject>();
    pc["transport"] = "USB_HID";
    pc["state"]     = usbStateToString(usb.state);
    pc["connected"] = (usb.state == UsbConnState::CONNECTED);
    pc["mounted"]               = usb.mounted;
    pc["suspended"]             = usb.suspended;
    pc["hw_suspended"]          = usb.hw_suspended;
    pc["hid_ready"]             = usb.hid_ready;
    pc["remote_wakeup_enabled"] = usb.remote_wakeup_enabled;
    pc["last_event"]            = usb.last_event;

    JsonObject t = doc["task"].to<JsonObject>();
    t["state"]             = taskStateToString(task.state);
    t["task_id"]           = task.task_id;
    t["name"]              = task.name;
    t["current_step"]      = task.current_step;
    t["total_steps"]       = task.total_steps;
    t["iteration"]         = task.iteration;
    t["repeat_count"]      = task.repeat_count;
    t["next_action_in_ms"] = task.next_action_in_ms;
    t["waiting_for_pc"]    = task.waiting_for_pc;
    if (!task.last_error.isEmpty()) {
        t["last_error"] = task.last_error;
    }

    sendJson(200, doc);
}

void ApiServer::handleImmediate() {
    if (!requireAuth()) return;

    String body = server_.arg("plain");
    if (body.length() > MAX_JSON_BODY_BYTES) {
        sendError(413, "Dữ liệu gửi lên quá lớn");
        return;
    }

    JsonDocument req;
    DeserializationError err = deserializeJson(req, body);
    if (err) {
        sendError(400, String("Dữ liệu JSON không hợp lệ: ") + err.c_str());
        return;
    }

    ImmediateCommand cmd;
    String policy = req["conflict_policy"] | "pause_and_resume";
    policy.toLowerCase();
    if (policy == "reject") {
        cmd.conflict_policy = ConflictPolicy::REJECT;
    } else if (policy == "override") {
        cmd.conflict_policy = ConflictPolicy::OVERRIDE;
    } else {
        cmd.conflict_policy = ConflictPolicy::PAUSE_AND_RESUME;
    }

    String parseErr;
    if (req["steps"].is<JsonArrayConst>()) {
        if (!parseStepsArray(req["steps"].as<JsonArrayConst>(), cmd.steps, parseErr)) {
            sendError(400, parseErr);
            return;
        }
    } else if (!req["text"].isNull()) {
        // Convenient shorthand: {"text": "hello"}
        ActionStep s;
        s.type         = StepType::TEXT;
        s.text         = req["text"] | "";
        s.delay_min_ms = req["char_delay_min_ms"] | DEFAULT_CHAR_DELAY_MIN;
        s.delay_max_ms = req["char_delay_max_ms"] | DEFAULT_CHAR_DELAY_MAX;
        cmd.steps.push_back(s);
    } else if (req["keys"].is<JsonArrayConst>()) {
        // Convenient shorthand: {"keys": ["CTRL", "S"]}
        ActionStep s;
        s.type    = StepType::KEY;
        s.hold_ms = req["hold_ms"] | DEFAULT_KEY_HOLD_MS;
        for (JsonVariantConst k : req["keys"].as<JsonArrayConst>()) {
            if (k.is<const char*>()) {
                s.keys.push_back(String(k.as<const char*>()));
            }
        }
        cmd.steps.push_back(s);
    } else {
        sendError(400, "Cần cung cấp 'steps', 'text', hoặc 'keys'");
        return;
    }

    String execErr;
    int httpCode = 200;
    if (!engine_->submitImmediate(cmd, execErr, httpCode)) {
        sendError(httpCode, execErr);
        return;
    }

    JsonDocument res;
    res["ok"]         = true;
    res["steps_count"] = cmd.steps.size();
    sendJson(200, res);
}

void ApiServer::handleTaskStart() {
    if (!requireAuth()) return;

    String body = server_.arg("plain");
    if (body.length() > MAX_JSON_BODY_BYTES) {
        sendError(413, "Dữ liệu gửi lên quá lớn");
        return;
    }

    JsonDocument req;
    DeserializationError err = deserializeJson(req, body);
    if (err) {
        sendError(400, String("Dữ liệu JSON không hợp lệ: ") + err.c_str());
        return;
    }

    PeriodicTaskConfig cfg;
    cfg.task_id             = req["task_id"] | "";
    if (cfg.task_id.isEmpty()) {
        cfg.task_id = "task-" + String(millis());
    }
    cfg.name                = req["name"] | "Periodic Task";
    cfg.repeat_count        = req["repeat_count"] | 0U;
    cfg.start_delay_ms      = req["start_delay_ms"] | 0U;
    cfg.loop_delay_min_ms   = req["loop_delay_min_ms"] | 1000U;
    cfg.loop_delay_max_ms   = req["loop_delay_max_ms"] | cfg.loop_delay_min_ms;
    cfg.pause_on_disconnect = req["pause_on_disconnect"] | true;

    if (cfg.loop_delay_max_ms < cfg.loop_delay_min_ms) {
        cfg.loop_delay_max_ms = cfg.loop_delay_min_ms;
    }

    String parseErr;
    if (!parseStepsArray(req["steps"].as<JsonArrayConst>(), cfg.steps, parseErr)) {
        sendError(400, parseErr);
        return;
    }

    String startErr;
    if (!engine_->startPeriodic(cfg, startErr)) {
        sendError(400, startErr);
        return;
    }

    JsonDocument res;
    res["ok"]          = true;
    res["task_id"]     = cfg.task_id;
    res["steps_count"] = cfg.steps.size();
    sendJson(200, res);
}

void ApiServer::handleTaskGet() {
    if (!requireAuth()) return;

    TaskStatusSnapshot st = engine_->getStatus();
    PeriodicTaskConfig cfg;
    bool hasCfg = engine_->getCurrentTaskConfig(cfg);

    JsonDocument doc;
    doc["ok"]                = true;
    doc["state"]             = taskStateToString(st.state);
    doc["task_id"]           = st.task_id;
    doc["name"]              = st.name;
    doc["current_step"]      = st.current_step;
    doc["total_steps"]       = st.total_steps;
    doc["iteration"]         = st.iteration;
    doc["repeat_count"]      = st.repeat_count;
    doc["next_action_in_ms"] = st.next_action_in_ms;
    doc["waiting_for_pc"]    = st.waiting_for_pc;

    if (hasCfg) {
        JsonObject c = doc["config"].to<JsonObject>();
        c["start_delay_ms"]      = cfg.start_delay_ms;
        c["loop_delay_min_ms"]   = cfg.loop_delay_min_ms;
        c["loop_delay_max_ms"]   = cfg.loop_delay_max_ms;
        c["pause_on_disconnect"] = cfg.pause_on_disconnect;
    }
    sendJson(200, doc);
}

void ApiServer::handleTaskPause() {
    if (!requireAuth()) return;
    if (!engine_->pause()) {
        sendError(409, "Không có tác vụ lặp nào đang chạy để tạm dừng");
        return;
    }
    JsonDocument doc;
    doc["ok"]    = true;
    doc["state"] = "PAUSED";
    sendJson(200, doc);
}

void ApiServer::handleTaskResume() {
    if (!requireAuth()) return;
    if (!engine_->resume()) {
        sendError(409, "Không có tác vụ lặp nào đang tạm dừng để tiếp tục");
        return;
    }
    JsonDocument doc;
    doc["ok"]    = true;
    doc["state"] = "RUNNING";
    sendJson(200, doc);
}

void ApiServer::handleTaskStop() {
    if (!requireAuth()) return;
    engine_->stop();
    JsonDocument doc;
    doc["ok"]    = true;
    doc["state"] = "IDLE";
    sendJson(200, doc);
}

void ApiServer::handleHidReleaseAll() {
    if (!requireAuth()) return;
    engine_->emergencyRelease();
    JsonDocument doc;
    doc["ok"]      = true;
    doc["message"] = "Released all HID keys";
    sendJson(200, doc);
}

void ApiServer::handleHidWakeup() {
    if (!requireAuth()) return;

    uint32_t waitMs = WAKEUP_POLL_TIMEOUT_MS;
    if (server_.hasArg("wait_ms")) {
        uint32_t reqWait = static_cast<uint32_t>(server_.arg("wait_ms").toInt());
        if (reqWait > 0 && reqWait <= WAKEUP_POLL_TIMEOUT_MS) {
            waitMs = reqWait;
        }
    }

    WakeupResult res = hid_->remoteWakeup(waitMs);
    const UsbStatusSnapshot& usb = res.final_status;

    JsonDocument doc;
    doc["ok"]          = res.wakeup_sent;
    doc["wakeup_sent"] = res.wakeup_sent;
    doc["pc_awake"]    = res.pc_awake;
    doc["method"]      = res.method;
    doc["waited_ms"]   = res.waited_ms;
    doc["message"]     = res.message;

    JsonObject pc = doc["pc_connection"].to<JsonObject>();
    pc["transport"]             = "USB_HID";
    pc["state"]                 = usbStateToString(usb.state);
    pc["connected"]             = (usb.state == UsbConnState::CONNECTED);
    pc["mounted"]               = usb.mounted;
    pc["suspended"]             = usb.suspended;
    pc["hw_suspended"]          = usb.hw_suspended;
    pc["hid_ready"]             = usb.hid_ready;
    pc["remote_wakeup_enabled"] = usb.remote_wakeup_enabled;
    pc["last_event"]            = usb.last_event;

    sendJson(res.wakeup_sent ? 200 : 409, doc);
}

void ApiServer::handleHidSleep() {
    if (!requireAuth()) return;

    uint32_t waitMs = WAKEUP_POLL_TIMEOUT_MS;
    if (server_.hasArg("wait_ms")) {
        uint32_t reqWait = static_cast<uint32_t>(server_.arg("wait_ms").toInt());
        if (reqWait > 0 && reqWait <= WAKEUP_POLL_TIMEOUT_MS) {
            waitMs = reqWait;
        }
    }

    engine_->emergencyRelease();
    WakeupResult res = hid_->sleepHost(waitMs);
    const UsbStatusSnapshot& usb = res.final_status;

    JsonDocument doc;
    doc["ok"]          = res.wakeup_sent;
    doc["sleep_sent"]  = res.wakeup_sent;
    doc["pc_sleeping"] = (usb.state == UsbConnState::SUSPENDED);
    doc["method"]      = res.method;
    doc["waited_ms"]   = res.waited_ms;
    doc["message"]     = res.message;

    JsonObject pc = doc["pc_connection"].to<JsonObject>();
    pc["transport"]             = "USB_HID";
    pc["state"]                 = usbStateToString(usb.state);
    pc["connected"]             = (usb.state == UsbConnState::CONNECTED);
    pc["mounted"]               = usb.mounted;
    pc["suspended"]             = usb.suspended;
    pc["hw_suspended"]          = usb.hw_suspended;
    pc["hid_ready"]             = usb.hid_ready;
    pc["remote_wakeup_enabled"] = usb.remote_wakeup_enabled;
    pc["last_event"]            = usb.last_event;

    sendJson(res.wakeup_sent ? 200 : 409, doc);
}

void ApiServer::handleHidReconnect() {
    if (!requireAuth()) return;

    uint32_t waitMs = WAKEUP_POLL_TIMEOUT_MS;
    if (server_.hasArg("wait_ms")) {
        uint32_t reqWait = static_cast<uint32_t>(server_.arg("wait_ms").toInt());
        if (reqWait > 0 && reqWait <= WAKEUP_POLL_TIMEOUT_MS) {
            waitMs = reqWait;
        }
    }
    bool force = false;
    if (server_.hasArg("force")) {
        String f = server_.arg("force");
        f.toLowerCase();
        force = (f == "1" || f == "true");
    }

    WakeupResult res = hid_->reconnectUsb(waitMs, force);
    const UsbStatusSnapshot& usb = res.final_status;

    JsonDocument doc;
    doc["ok"]        = res.pc_awake;
    doc["pc_awake"]  = res.pc_awake;
    doc["method"]    = res.method;
    doc["waited_ms"] = res.waited_ms;
    doc["message"]   = res.message;

    JsonObject pc = doc["pc_connection"].to<JsonObject>();
    pc["transport"]             = "USB_HID";
    pc["state"]                 = usbStateToString(usb.state);
    pc["connected"]             = (usb.state == UsbConnState::CONNECTED);
    pc["mounted"]               = usb.mounted;
    pc["suspended"]             = usb.suspended;
    pc["hw_suspended"]          = usb.hw_suspended;
    pc["hid_ready"]             = usb.hid_ready;
    pc["remote_wakeup_enabled"] = usb.remote_wakeup_enabled;
    pc["last_event"]            = usb.last_event;

    int httpCode = (res.method == "blocked_while_suspended") ? 409 : 200;
    sendJson(httpCode, doc);
}

void ApiServer::handleSystemReboot() {
    if (!requireAuth()) return;
    engine_->stop();
    wifi_->scheduleReboot(1000);
    JsonDocument doc;
    doc["ok"]      = true;
    doc["message"] = "Rebooting in 1 second";
    sendJson(200, doc);
}

void ApiServer::handleSystemResetWifi() {
    if (!requireAuth()) return;
    pendingWifiReset_ = true;
    wifiResetAtMs_    = millis() + 800;
    JsonDocument doc;
    doc["ok"]      = true;
    doc["ap_ssid"] = wifi_->getApSsid();
    doc["message"] = "Đang xóa cấu hình Wi-Fi và chuyển về chế độ SETUP_AP";
    sendJson(200, doc);
}

void ApiServer::handleSystemRotateKey() {
    if (!requireAuth()) return;
    if (!config_ || !storage_) {
        sendError(500, "Lỗi hệ thống lưu trữ");
        return;
    }
    config_->api_key = StorageManager::generateApiKey();
    storage_->save(*config_);

    JsonDocument doc;
    doc["ok"]             = true;
    doc["random_api_key"] = config_->api_key;
    doc["message"]        = "Đã tạo mới Random API Key (Static Key không thay đổi)";
    sendJson(200, doc);
}
