#pragma once

#include "config.h"

// ============================================================================
// Compile-Time Localized User-Facing Strings (VI / EN)
// Only the active REMOTEHID_LANG is compiled into firmware Flash.
// ============================================================================
namespace Str {

#if REMOTEHID_LANG == LANG_EN

// Auth & Generic API Errors
constexpr const char* ERR_UNAUTHORIZED        = "Unauthorized: invalid or missing X-API-Key";
constexpr const char* ERR_NOT_FOUND           = "Endpoint not found";
constexpr const char* ERR_SETUP_ONLY          = "Only available in SETUP_AP mode";
constexpr const char* ERR_INVALID_JSON        = "Invalid JSON payload";
constexpr const char* ERR_INVALID_JSON_PREFIX = "Invalid JSON payload: ";
constexpr const char* ERR_PAYLOAD_TOO_LARGE   = "Payload too large";
constexpr const char* ERR_NEED_STEPS_OR_KEYS  = "Must provide 'steps', 'text', or 'keys'";
constexpr const char* ERR_STORAGE_UNAVAILABLE = "Storage subsystem error";

// Step & Task Validation
constexpr const char* ERR_STEPS_ARRAY_EMPTY   = "Field 'steps' must be an array with at least 1 item";
constexpr const char* ERR_STEP_PREFIX         = "Step #";
constexpr const char* ERR_STEP_MUST_BE_OBJ    = " must be a JSON object";
constexpr const char* ERR_STEP_INVALID_TYPE   = ": invalid 'type' (expected 'text', 'key', or 'delay')";
constexpr const char* ERR_STEPS_EMPTY         = "Steps list must not be empty";
constexpr const char* ERR_STEPS_LIMIT_PREFIX  = "Steps count exceeds limit (";
constexpr const char* ERR_STEPS_LIMIT_SUFFIX  = ")";
constexpr const char* ERR_KEYS_RANGE_MID      = ": key count must be between 1 and ";
constexpr const char* ERR_UNSUPPORTED_KEY_MID = ": unsupported key '";
constexpr const char* ERR_QUOTE_SUFFIX        = "'";
constexpr const char* ERR_TEXT_EMPTY_SUFFIX   = ": text value must not be empty";

// Task Engine Execution Errors
constexpr const char* ERR_PC_USB_DISCONNECTED = "PC USB HID is not connected (disconnected or suspended)";
constexpr const char* ERR_IMMEDIATE_BUSY      = "Another immediate command is currently executing";
constexpr const char* ERR_PERIODIC_REJECT     = "Device is running a periodic task (conflict_policy=reject)";
constexpr const char* ERR_NO_TASK_TO_PAUSE    = "No running periodic task to pause";
constexpr const char* ERR_NO_TASK_TO_RESUME   = "No paused periodic task to resume";

// Wi-Fi Setup Errors
constexpr const char* ERR_WIFI_SSID_EMPTY     = "Wi-Fi SSID must not be empty";
constexpr const char* ERR_WIFI_NOT_FOUND      = "Wi-Fi network not found";
constexpr const char* ERR_WIFI_AUTH_FAILED    = "Wrong password or router rejected connection";
constexpr const char* ERR_WIFI_TIMEOUT        = "Connection timed out (15s) — please check password or signal";

// USB HID Power / Wakeup / Sleep / Reconnect Messages
constexpr const char* MSG_RELEASED_ALL        = "Released all HID keys";
constexpr const char* MSG_SLEEP_ALREADY       = "PC is already in Sleep (SUSPENDED) state";
constexpr const char* MSG_SLEEP_DISCONNECTED  = "USB is not connected to PC, cannot send Sleep";
constexpr const char* MSG_SLEEP_SEND_FAILED   = "Failed to send HID System Sleep report (HID endpoint not ready)";
constexpr const char* MSG_SLEEP_OK_PREFIX     = "Sent HID Sleep (0x82) — PC entered Sleep after ";
constexpr const char* MSG_SLEEP_WAIT_PREFIX   = "Sent HID Sleep (0x82) to PC — USB state after ";
constexpr const char* MSG_RECONN_BLOCKED      = "PC is sleeping (SUSPENDED) — blocked USB reset to preserve Remote Wakeup. Use 'Wake PC' instead!";
constexpr const char* MSG_RECONN_OK_PREFIX    = "Reset USB DWC2 controller and reconnected to PC after ";
constexpr const char* MSG_RECONN_WAIT_PREFIX  = "Reset USB DWC2 controller, but after ";
constexpr const char* MSG_WAKE_NUDGE          = "USB is active (Screen-Off / Modern Standby) — sent Left Shift nudge to wake display";
constexpr const char* MSG_WAKE_OK_PREFIX      = "PC woke up successfully (USB reconnected after ";
constexpr const char* MSG_WAKE_OK_SUFFIX      = " ms)";
constexpr const char* MSG_WAKE_BG_WATCH       = "Wake signal sent (watching in background for 10s in case PC resumes slowly); current state: ";
constexpr const char* MSG_WAKE_DCD_OK_PREFIX  = "Sent USB Resume (DCD) pulse — PC reconnected after ";
constexpr const char* MSG_WAKE_RST_OK_PREFIX  = "Woke PC and reset USB DWC2 successfully after ";
constexpr const char* MSG_WAKE_RST_WAIT_PRE   = "Sent Resume pulse + reset USB DWC2, but after ";
constexpr const char* MSG_MS_STILL_STATE      = " ms USB is still in state ";
constexpr const char* MSG_MS_COLON_SPACE      = " ms: ";
constexpr const char* MSG_MS_SUFFIX           = " ms";

// System Messages
constexpr const char* MSG_REBOOTING           = "Rebooting in 1 second";
constexpr const char* MSG_RESETTING_WIFI      = "Clearing Wi-Fi credentials and switching to SETUP_AP";
constexpr const char* MSG_KEY_ROTATED         = "Generated new Random API Key (Static Key unchanged)";

#else // LANG_VI (Default Vietnamese)

// Auth & Generic API Errors
constexpr const char* ERR_UNAUTHORIZED        = "Không có quyền truy cập: thiếu hoặc sai mã X-API-Key";
constexpr const char* ERR_NOT_FOUND           = "Không tìm thấy đường dẫn API";
constexpr const char* ERR_SETUP_ONLY          = "Chỉ khả dụng trong chế độ cài đặt SETUP_AP";
constexpr const char* ERR_INVALID_JSON        = "Dữ liệu JSON không hợp lệ";
constexpr const char* ERR_INVALID_JSON_PREFIX = "Dữ liệu JSON không hợp lệ: ";
constexpr const char* ERR_PAYLOAD_TOO_LARGE   = "Dữ liệu gửi lên quá lớn";
constexpr const char* ERR_NEED_STEPS_OR_KEYS  = "Cần cung cấp 'steps', 'text', hoặc 'keys'";
constexpr const char* ERR_STORAGE_UNAVAILABLE = "Lỗi hệ thống lưu trữ";

// Step & Task Validation
constexpr const char* ERR_STEPS_ARRAY_EMPTY   = "Trường 'steps' phải là mảng có ít nhất 1 phần tử";
constexpr const char* ERR_STEP_PREFIX         = "Bước #";
constexpr const char* ERR_STEP_MUST_BE_OBJ    = " phải là đối tượng JSON";
constexpr const char* ERR_STEP_INVALID_TYPE   = ": loại 'type' không hợp lệ ('text', 'key', hoặc 'delay')";
constexpr const char* ERR_STEPS_EMPTY         = "Danh sách bước (steps) không được rỗng";
constexpr const char* ERR_STEPS_LIMIT_PREFIX  = "Số lượng bước vượt quá giới hạn (";
constexpr const char* ERR_STEPS_LIMIT_SUFFIX  = ")";
constexpr const char* ERR_KEYS_RANGE_MID      = ": số phím phải từ 1 đến ";
constexpr const char* ERR_UNSUPPORTED_KEY_MID = ": không hỗ trợ phím '";
constexpr const char* ERR_QUOTE_SUFFIX        = "'";
constexpr const char* ERR_TEXT_EMPTY_SUFFIX   = ": chuỗi văn bản bị rỗng";

// Task Engine Execution Errors
constexpr const char* ERR_PC_USB_DISCONNECTED = "Máy tính chưa kết nối USB HID (đã ngắt hoặc đang ngủ)";
constexpr const char* ERR_IMMEDIATE_BUSY      = "Đang thực thi một lệnh trực tiếp khác";
constexpr const char* ERR_PERIODIC_REJECT     = "Thiết bị đang chạy tác vụ lặp (conflict_policy=reject)";
constexpr const char* ERR_NO_TASK_TO_PAUSE    = "Không có tác vụ lặp nào đang chạy để tạm dừng";
constexpr const char* ERR_NO_TASK_TO_RESUME   = "Không có tác vụ lặp nào đang tạm dừng để tiếp tục";

// Wi-Fi Setup Errors
constexpr const char* ERR_WIFI_SSID_EMPTY     = "Tên mạng Wi-Fi (SSID) không được để trống";
constexpr const char* ERR_WIFI_NOT_FOUND      = "Không tìm thấy mạng Wi-Fi này";
constexpr const char* ERR_WIFI_AUTH_FAILED    = "Sai mật khẩu hoặc Router từ chối kết nối";
constexpr const char* ERR_WIFI_TIMEOUT        = "Hết thời gian kết nối (15 giây) — vui lòng kiểm tra lại mật khẩu hoặc sóng Wi-Fi";

// USB HID Power / Wakeup / Sleep / Reconnect Messages
constexpr const char* MSG_RELEASED_ALL        = "Đã nhả toàn bộ phím HID";
constexpr const char* MSG_SLEEP_ALREADY       = "PC hiện đã đang ở trạng thái ngủ (SUSPENDED)";
constexpr const char* MSG_SLEEP_DISCONNECTED  = "USB chưa kết nối PC nên không thể gửi lệnh Sleep";
constexpr const char* MSG_SLEEP_SEND_FAILED   = "Không thể gửi HID System Sleep report (HID endpoint chưa sẵn sàng)";
constexpr const char* MSG_SLEEP_OK_PREFIX     = "Đã gửi lệnh HID Sleep (0x82) — PC đã chuyển sang trạng thái ngủ sau ";
constexpr const char* MSG_SLEEP_WAIT_PREFIX   = "Đã gửi lệnh HID Sleep (0x82) tới PC — trạng thái USB sau ";
constexpr const char* MSG_RECONN_BLOCKED      = "PC đang ngủ (SUSPENDED) — đã chặn reset USB để giữ nguyên quyền Remote Wakeup. Hãy bấm 'Đánh thức PC'!";
constexpr const char* MSG_RECONN_OK_PREFIX    = "Đã reset bộ điều khiển USB DWC2 và kết nối lại PC sau ";
constexpr const char* MSG_RECONN_WAIT_PREFIX  = "Đã reset bộ điều khiển USB DWC2 nhưng sau ";
constexpr const char* MSG_WAKE_NUDGE          = "USB đang hoạt động (tắt màn hình / Modern Standby) — đã gửi nhịp phím Shift để bật màn hình";
constexpr const char* MSG_WAKE_OK_PREFIX      = "Đã đánh thức PC thành công (USB đã kết nối lại sau ";
constexpr const char* MSG_WAKE_OK_SUFFIX      = " ms)";
constexpr const char* MSG_WAKE_BG_WATCH       = "Đã gửi tín hiệu đánh thức (đang tiếp tục tự nối lại USB nền thêm 10s nếu PC thức chậm); trạng thái hiện tại: ";
constexpr const char* MSG_WAKE_DCD_OK_PREFIX  = "Đã phát xung USB Resume (DCD) — PC đã kết nối lại sau ";
constexpr const char* MSG_WAKE_RST_OK_PREFIX  = "Đã đánh thức & reset USB DWC2 thành công sau ";
constexpr const char* MSG_WAKE_RST_WAIT_PRE   = "Đã phát xung Resume + reset USB DWC2 nhưng sau ";
constexpr const char* MSG_MS_STILL_STATE      = " ms USB vẫn ở trạng thái ";
constexpr const char* MSG_MS_COLON_SPACE      = " ms: ";
constexpr const char* MSG_MS_SUFFIX           = " ms";

// System Messages
constexpr const char* MSG_REBOOTING           = "Đang khởi động lại sau 1 giây";
constexpr const char* MSG_RESETTING_WIFI      = "Đang xóa cấu hình Wi-Fi và chuyển về chế độ SETUP_AP";
constexpr const char* MSG_KEY_ROTATED         = "Đã tạo mới Random API Key (Static Key không thay đổi)";

#endif

} // namespace Str
