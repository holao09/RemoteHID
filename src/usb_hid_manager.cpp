#include "usb_hid_manager.h"
#include "config.h"

#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDSystemControl.h>
#include "tusb.h"
#include "device/dcd.h"
#include "soc/usb_struct.h"

static USBHIDKeyboard      g_keyboard;
static USBHIDSystemControl g_sysControl;
static UsbHidManager*      g_hidInstance = nullptr;
#if REMOTEHID_DEBUG
USBCDC USBSerial;
#endif

// USB 2.0 Compliance (USB 1.1.20):
// Arduino-ESP32 defaults to bcdUSB=0x0200 but returns a 5-byte BOS descriptor.
// Devices with bcdUSB <= 0x0200 must STALL GET_DESCRIPTOR(BOS) (return NULL).
extern "C" const uint8_t* __wrap_tud_descriptor_bos_cb(void) {
    return nullptr;
}

void UsbHidManager::usbEventCallback(void* arg, esp_event_base_t event_base,
                                     int32_t event_id, void* event_data) {
    (void)arg;
    UsbHidManager* self = g_hidInstance;
    if (!self || event_base != ARDUINO_USB_EVENTS) {
        return;
    }

    switch (event_id) {
        case ARDUINO_USB_STARTED_EVENT:
            self->started_             = true;
            self->everMounted_         = true;
            self->suspended_           = false;
            self->remoteWakeupEnabled_ = false;
            self->lastEvent_           = "STARTED";
            break;
        case ARDUINO_USB_STOPPED_EVENT:
            self->started_             = false;
            self->suspended_           = false;
            self->remoteWakeupEnabled_ = false;
            self->lastEvent_           = "STOPPED";
            break;
        case ARDUINO_USB_SUSPEND_EVENT:
            self->suspended_ = true;
            self->lastEvent_ = "SUSPEND";
            if (event_data) {
                auto* d = static_cast<arduino_usb_event_data_t*>(event_data);
                self->remoteWakeupEnabled_ = d->suspend.remote_wakeup_en;
            }
            break;
        case ARDUINO_USB_RESUME_EVENT:
            self->suspended_           = false;
            self->remoteWakeupEnabled_ = false;
            self->lastEvent_           = "RESUME";
            break;
        default:
            break;
    }
}

void UsbHidManager::begin() {
    g_hidInstance = this;
    USB.productName("RemoteHID Keyboard");
    USB.manufacturerName("RemoteHID");
    // Match real USB keyboard descriptors: 100mA power budget + Remote Wakeup attribute
    USB.usbPower(100);
    USB.usbAttributes(TUSB_DESC_CONFIG_ATT_REMOTE_WAKEUP);
#if !REMOTEHID_DEBUG
    // Pure single-interface USB HID (Keyboard + System Control Sleep)
    // Bump PID to 0x8202 so Windows reads the updated HID report descriptor cleanly
    USB.usbClass(0x00);
    USB.usbSubClass(0x00);
    USB.usbProtocol(0x00);
    USB.PID(0x8202);
#endif
    USB.onEvent(usbEventCallback);
#if REMOTEHID_DEBUG
    USBSerial.begin();
#endif
    g_keyboard.begin();
    g_sysControl.begin();
    USB.begin();
    LOG_PRINTLN("USB HID Keyboard + System Control initialized (100mA + Remote Wakeup)");
}

bool UsbHidManager::isHwSuspended() const {
    // USB0.dsts bit 0 = USB_SUSPSTS (1 = USB OTG hardware bus suspended)
    return (USB0.dsts & 0x01U) != 0;
}

UsbStatusSnapshot UsbHidManager::getStatus() const {
    UsbStatusSnapshot snap;
    bool mounted     = tud_mounted();
    bool hwSuspended = isHwSuspended();
    bool swSuspended = tud_suspended() || suspended_;
    // On some xHCI hosts entering S3 Sleep, TinyUSB receives STOPPED/BUS_RESET right before
    // the bus goes idle (clearing tud_suspended), while hardware USB_DSTS.USB_SUSPSTS is 1.
    bool effectiveSuspended = swSuspended || (everMounted_ && !mounted && hwSuspended);
    bool hidReady = tud_hid_ready();

    snap.mounted               = mounted;
    snap.suspended             = effectiveSuspended;
    snap.hw_suspended          = hwSuspended;
    snap.hid_ready             = hidReady;
    snap.remote_wakeup_enabled = remoteWakeupEnabled_;
    snap.last_event            = const_cast<const char*>(lastEvent_);

    if (effectiveSuspended) {
        snap.state = UsbConnState::SUSPENDED;
    } else if (!mounted) {
        snap.state = UsbConnState::DISCONNECTED;
    } else {
        snap.state = UsbConnState::CONNECTED;
    }
    return snap;
}

bool UsbHidManager::isConnected() const {
    return tud_mounted() && !tud_suspended();
}

bool UsbHidManager::pressKeys(const std::vector<uint8_t>& keycodes) {
    if (!isConnected()) {
        return false;
    }
    for (uint8_t code : keycodes) {
        g_keyboard.press(code);
    }
    return true;
}

bool UsbHidManager::typeChar(char c) {
    if (!isConnected()) {
        return false;
    }
    if (c == '\r') {
        return true; // Skip CR in CRLF; LF handles Enter
    }
    if (c == '\n') {
        g_keyboard.write(KEY_RETURN);
    } else if (c == '\t') {
        g_keyboard.write(KEY_TAB);
    } else {
        g_keyboard.write(static_cast<uint8_t>(c));
    }
    return true;
}

void UsbHidManager::releaseAll() {
    g_keyboard.releaseAll();
    g_sysControl.release();
}

WakeupResult UsbHidManager::sleepHost(uint32_t maxPollMs) {
    WakeupResult res;
    if (maxPollMs > WAKEUP_POLL_TIMEOUT_MS) {
        maxPollMs = WAKEUP_POLL_TIMEOUT_MS;
    }

    uint32_t start = millis();
    UsbStatusSnapshot cur = getStatus();
    if (cur.state != UsbConnState::CONNECTED) {
        res.wakeup_sent  = false;
        res.pc_awake     = false;
        res.waited_ms    = 0;
        res.method       = "not_connected";
        res.final_status = cur;
        res.message      = (cur.state == UsbConnState::SUSPENDED)
                               ? "PC hiện đã đang ở trạng thái ngủ (SUSPENDED)"
                               : "USB chưa kết nối PC nên không thể gửi lệnh Sleep";
        return res;
    }

    // Cancel any active post-wakeup watcher so it won't accidentally wake the PC back up
    postWakeWatch_ = false;
    g_keyboard.releaseAll();

    // Send standard USB HID System Control: System Sleep (Usage 0x82 -> SYSTEM_CONTROL_STANDBY)
    size_t sent = g_sysControl.press(SYSTEM_CONTROL_STANDBY);
    vTaskDelay(pdMS_TO_TICKS(80));
    g_sysControl.release();

    res.wakeup_sent = (sent > 0);
    res.method      = "hid_system_sleep";

    // Poll up to maxPollMs (default 5s) to detect PC entering SUSPENDED state
    while ((millis() - start) < maxPollMs) {
        UsbStatusSnapshot st = getStatus();
        if (st.state == UsbConnState::SUSPENDED) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(WAKEUP_POLL_INTERVAL_MS));
    }

    res.waited_ms    = millis() - start;
    res.final_status = getStatus();
    res.pc_awake     = (res.final_status.state == UsbConnState::CONNECTED);

    if (!res.wakeup_sent) {
        res.message = "Không thể gửi HID System Sleep report (HID endpoint chưa sẵn sàng)";
    } else if (res.final_status.state == UsbConnState::SUSPENDED) {
        res.message = "Đã gửi lệnh HID Sleep (0x82) — PC đã chuyển sang trạng thái ngủ sau " +
                      String(res.waited_ms) + " ms";
    } else {
        res.message = "Đã gửi lệnh HID Sleep (0x82) tới PC — trạng thái USB sau " +
                      String(res.waited_ms) + " ms: " + String(usbStateToString(res.final_status.state));
    }
    return res;
}

void UsbHidManager::resetUsbController() {
    // Full DWC2 OTG core reset + 250ms D+ detach debounce + fresh DCD re-init
    // (recovers wedged USB state after PC S3 Sleep without rebooting Wi-Fi/ESP32)
    dcd_int_disable(0);
    dcd_disconnect(0);
    started_             = false;
    suspended_           = false;
    remoteWakeupEnabled_ = false;
    lastEvent_           = "RESET";
    vTaskDelay(pdMS_TO_TICKS(250));
    dcd_init(0);
    dcd_int_enable(0);
}

void UsbHidManager::tick() {
    if (!postWakeWatch_) {
        return;
    }
    uint32_t now = millis();
    if (tud_mounted() && !tud_suspended() && !suspended_) {
        postWakeWatch_ = false;
        g_keyboard.press(KEY_LEFT_SHIFT);
        vTaskDelay(pdMS_TO_TICKS(40));
        g_keyboard.releaseAll();
        return;
    }
    if (static_cast<int32_t>(now - postWakeUntilMs_) >= 0) {
        postWakeWatch_ = false;
        return;
    }
    if (!isHwSuspended() && static_cast<int32_t>(now - nextAutoResetAtMs_) >= 0) {
        resetUsbController();
        nextAutoResetAtMs_ = millis() + 3000;
    }
}

bool UsbHidManager::waitForConnected(uint32_t maxWaitMs) const {
    uint32_t start = millis();
    while ((millis() - start) < maxWaitMs) {
        if (tud_mounted() && !tud_suspended() && !suspended_) {
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(WAKEUP_POLL_INTERVAL_MS));
    }
    return tud_mounted() && !tud_suspended() && !suspended_;
}

WakeupResult UsbHidManager::reconnectUsb(uint32_t maxPollMs, bool force) {
    WakeupResult res;
    if (maxPollMs > WAKEUP_POLL_TIMEOUT_MS) {
        maxPollMs = WAKEUP_POLL_TIMEOUT_MS;
    }

    // Protect active S3 Remote Wakeup state: do not disconnect D+ while PC is suspended
    UsbStatusSnapshot cur = getStatus();
    if (!force && cur.state == UsbConnState::SUSPENDED) {
        res.wakeup_sent  = false;
        res.pc_awake     = false;
        res.waited_ms    = 0;
        res.method       = "blocked_while_suspended";
        res.final_status = getStatus();
        res.message      = "PC đang ngủ (SUSPENDED) — đã chặn reset USB để giữ nguyên quyền Remote Wakeup. Hãy bấm 'Đánh thức PC'!";
        return res;
    }

    uint32_t start = millis();
    res.wakeup_sent = true;
    res.method      = "usb_controller_reset";

    resetUsbController();

    uint32_t elapsed   = millis() - start;
    uint32_t remaining = (elapsed < maxPollMs) ? (maxPollMs - elapsed) : 0;
    if (remaining > 0) {
        waitForConnected(remaining);
    }

    res.waited_ms    = millis() - start;
    res.final_status = getStatus();
    res.pc_awake     = (res.final_status.state == UsbConnState::CONNECTED);
    if (res.pc_awake) {
        res.message = "Đã reset bộ điều khiển USB DWC2 và kết nối lại PC sau " + String(res.waited_ms) + " ms";
    } else {
        res.message = "Đã reset bộ điều khiển USB DWC2 nhưng sau " + String(res.waited_ms) +
                      " ms USB vẫn ở trạng thái " + String(usbStateToString(res.final_status.state));
    }
    return res;
}

WakeupResult UsbHidManager::remoteWakeup(uint32_t maxPollMs) {
    WakeupResult res;
    if (maxPollMs > WAKEUP_POLL_TIMEOUT_MS) {
        maxPollMs = WAKEUP_POLL_TIMEOUT_MS;
    }

    uint32_t overallStart = millis();
    UsbStatusSnapshot cur = getStatus();
    bool mounted          = cur.mounted;
    bool suspended        = (cur.state == UsbConnState::SUSPENDED);

    // Tier 1: PC is awake / Screen-Off / Modern Standby (USB active) -> harmless Shift tap
    if (mounted && !suspended) {
        g_keyboard.press(KEY_LEFT_SHIFT);
        vTaskDelay(pdMS_TO_TICKS(40));
        g_keyboard.releaseAll();

        res.wakeup_sent  = true;
        res.pc_awake     = true;
        res.waited_ms    = millis() - overallStart;
        res.method       = "hid_key_nudge";
        res.message      = "USB đang hoạt động (tắt màn hình / Modern Standby) — đã gửi nhịp phím Shift để bật màn hình";
        res.final_status = getStatus();
        return res;
    }

    // Tier 2: PC is in USB Suspend (S3 Sleep)
    // Note: dcd_remote_wakeup(0) clears USB0.dsts.USB_SUSPSTS immediately on the ESP32 side,
    // while a desktop PC takes ~2.0-4.5s for motherboard/xHCI to finish S3 resume.
    // Therefore wait >=2500ms before running resetUsbController(), then poll remaining time up to 5s,
    // and arm postWakeWatch_ for 10s extra in case the PC wakes slowly.
    if (suspended) {
        bool sent = tud_remote_wakeup();
        if (!sent) {
            dcd_remote_wakeup(0);
            res.method = "dcd_remote_wakeup";
        } else {
            res.method = "usb_remote_wakeup";
        }
        res.wakeup_sent = true;

        bool didAutoResetUsb = false;
        uint32_t resetTriggerMs = (maxPollMs >= 3000) ? 2500 : (maxPollMs / 2);

        while ((millis() - overallStart) < maxPollMs) {
            if (tud_mounted() && !tud_suspended() && !suspended_) {
                break;
            }
            uint32_t elapsed = millis() - overallStart;
            if (!didAutoResetUsb && elapsed >= resetTriggerMs && !isHwSuspended()) {
                didAutoResetUsb = true;
                resetUsbController();
                res.method = "usb_wakeup_auto_reconnect";
            }
            vTaskDelay(pdMS_TO_TICKS(WAKEUP_POLL_INTERVAL_MS));
        }

        if (tud_mounted() && !tud_suspended() && !suspended_) {
            postWakeWatch_ = false;
            g_keyboard.press(KEY_LEFT_SHIFT);
            vTaskDelay(pdMS_TO_TICKS(40));
            g_keyboard.releaseAll();
        } else {
            // Keep watching in background for 10 more seconds in case PC takes >5s to wake xHCI
            postWakeWatch_     = true;
            postWakeUntilMs_   = millis() + 10000;
            nextAutoResetAtMs_ = millis() + 1500;
        }

        res.waited_ms    = millis() - overallStart;
        res.final_status = getStatus();
        res.pc_awake     = (res.final_status.state == UsbConnState::CONNECTED);
        if (res.pc_awake) {
            res.message = "Đã đánh thức PC thành công (USB đã kết nối lại sau " + String(res.waited_ms) + " ms)";
        } else {
            res.message = "Đã gửi tín hiệu đánh thức (đang tiếp tục tự nối lại USB nền thêm 10s nếu PC thức chậm); trạng thái hiện tại: " +
                          String(usbStateToString(res.final_status.state));
        }
        return res;
    }

    // Tier 3: USB was already unmounted (DISCONNECTED) -> try hardware DCD resume pulse first (1.5s),
    // then full DWC2 USB controller reset + poll remaining budget up to maxPollMs (5s).
    res.wakeup_sent = true;
    dcd_remote_wakeup(0);
    uint32_t firstWait = min<uint32_t>(1500, maxPollMs);
    if (waitForConnected(firstWait)) {
        g_keyboard.press(KEY_LEFT_SHIFT);
        vTaskDelay(pdMS_TO_TICKS(40));
        g_keyboard.releaseAll();

        res.method       = "dcd_remote_wakeup";
        res.waited_ms    = millis() - overallStart;
        res.final_status = getStatus();
        res.pc_awake     = (res.final_status.state == UsbConnState::CONNECTED);
        res.message      = "Đã phát xung USB Resume (DCD) — PC đã kết nối lại sau " + String(res.waited_ms) + " ms";
        return res;
    }

    // Full DWC2 controller reset (500ms detach + dcd_init) to clear wedged USB OTG state
    resetUsbController();
    res.method = "usb_controller_reset";

    uint32_t elapsed   = millis() - overallStart;
    uint32_t remaining = (elapsed < maxPollMs) ? (maxPollMs - elapsed) : 0;
    if (remaining > 0 && waitForConnected(remaining)) {
        g_keyboard.press(KEY_LEFT_SHIFT);
        vTaskDelay(pdMS_TO_TICKS(40));
        g_keyboard.releaseAll();
    }

    res.waited_ms    = millis() - overallStart;
    res.final_status = getStatus();
    res.pc_awake     = (res.final_status.state == UsbConnState::CONNECTED);
    if (res.pc_awake) {
        res.message = "Đã đánh thức & reset USB DWC2 thành công sau " + String(res.waited_ms) + " ms";
    } else {
        res.message = "Đã phát xung Resume + reset USB DWC2 nhưng sau " + String(res.waited_ms) +
                      " ms USB vẫn ở trạng thái " + String(usbStateToString(res.final_status.state));
    }
    return res;
}
