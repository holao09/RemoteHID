# RemoteHID — ESP32-S3 SuperMini Remote USB Keyboard

Thiết bị phần cứng giả lập bàn phím USB có dây (Native USB HID qua TinyUSB) chạy trên **ESP32-S3 SuperMini**, hỗ trợ cấu hình Wi-Fi lần đầu qua Captive Portal và điều khiển từ xa qua **REST API / Web Dashboard**.

## Tính năng chính
- **Native USB HID Keyboard (Plug & Play):** Cắm thẳng vào máy tính nhận ngay như bàn phím USB vật lý, không cần cài driver hay phần mềm trên PC.
- **Chế độ Setup (`SETUP_AP`):**
  - Lần đầu khởi động (hoặc khi kết nối Wi-Fi thất bại **3 lần liên tiếp**), thiết bị tự phát Wi-Fi `RemoteHID-XXXX` (mật khẩu mặc định `12345678`) kèm **Captive Portal** (`http://192.168.4.1`).
  - Hỗ trợ quét mạng Wi-Fi, kiểm tra kết nối trực tiếp bằng chế độ `AP+STA` trước khi lưu vào **NVS Flash**, trả về IP LAN và `X-API-Key`.
  - Cơ chế chống rớt AP vĩnh viễn khi mất điện: nếu ở AP quá 5 phút không ai truy cập cấu hình, tự thử kết nối lại Wi-Fi đã lưu.
- **Chế độ Run (`RUN`):**
  - Truy vấn trạng thái thực tế kết nối USB với PC (`CONNECTED` / `SUSPENDED` / `DISCONNECTED`), mạng Wi-Fi, RAM và tiến độ Task đang chạy.
  - **Mệnh lệnh trực tiếp (Immediate):** Gửi phím đơn, tổ hợp phím (`CTRL+C`, `ALT+TAB`, `WIN+L`, `F1-F12`...), gõ chuỗi văn bản với độ trễ ngẫu nhiên giống người gõ thật, hỗ trợ `conflict_policy` (`pause_and_resume`, `reject`, `override`).
  - **Mệnh lệnh tự động lặp chu kỳ (Periodic Task):** Chạy kịch bản nhiều bước với độ trễ ngẫu nhiên giữa từng phím và từng chu kỳ, hỗ trợ `start / pause / resume / stop`, tự tạm dừng khi PC ngắt USB.
  - **Bảo mật 2 API Key song song (`X-API-Key` hoặc `Authorization: Bearer`):**
    - **Static Key (không đổi):** Mặc định `RemoteHID-Static-Key-2026` (có thể đổi khi build trong `include/config.h` hoặc `-DSTATIC_API_KEY`). Không bao giờ thay đổi khi reset/reboot.
    - **Random Key (ngẫu nhiên):** Tự sinh 24 ký tự hex bằng bộ sinh số ngẫu nhiên phần cứng `esp_random()`, lưu trong NVS Flash và có thể đổi mới bất cứ lúc nào qua nút **Đổi Random Key** hoặc `POST /api/v1/system/rotate-key`.
  - **Web Dashboard nhúng sẵn** tại `http://<IP>/` hoặc `http://remotehid.local/`.

## Đèn LED trạng thái & Nút nhấn BOOT
- **LED RGB WS2812 (`GPIO48` trên SuperMini / `GPIO21` trên ESP32-S3 Zero):**
  - **Vàng nháy nhanh:** Đang ở `SETUP_AP`.
  - **Xanh dương nháy chậm:** Đang kết nối Wi-Fi (`WIFI_CONNECTING`).
  - **Xanh lá sáng tĩnh:** `RUN` — Wi-Fi OK & PC USB `CONNECTED`.
  - **Cam nháy kép:** `RUN` — Wi-Fi OK nhưng PC USB chưa kết nối / đang Sleep.
  - **Tím nháy đều:** Đang thực thi lệnh / Periodic Task.
  - **Xanh ngọc (Cyan) nháy chậm:** Periodic Task đang `PAUSED`.
  - **Đỏ chớp nhanh:** Emergency Stop / Factory Reset.
- **Nút `BOOT` (`GPIO0`):**
  - **Nhấn nhanh 1 lần:** Emergency Stop (dừng mọi task và nhả toàn bộ phím ngay lập tức).
  - **Nhấn giữ 5 giây:** Xóa Wi-Fi và chuyển thiết bị về `SETUP_AP`.

## Hướng dẫn Build & Nạp Firmware (PlatformIO)

Có 3 môi trường trong [platformio.ini](platformio.ini):
- `esp32s3_dev` *(mặc định)*: Composite USB (**HID Keyboard + USB CDC Serial**) — vừa gõ phím vừa xem log Serial và nạp code tự động.
- `esp32s3_release`: **Thuần USB HID Keyboard** (tắt cổng COM ảo). *Lưu ý: khi nạp lại code ở bản release, giữ nút `BOOT` rồi cắm dây USB vào PC để vào Download Mode.*
- `esp32s3_zero`: Dành cho Waveshare ESP32-S3 Zero (LED RGB ở `GPIO21`).

```powershell
# Biên dịch bản dev
python -m platformio run -e esp32s3_dev

# Nạp firmware vào mạch ESP32-S3 SuperMini
python -m platformio run -e esp32s3_dev -t upload

# Mở Serial Monitor xem log (115200 baud)
python -m platformio device monitor

# Biên dịch & nạp bản release thuần USB HID
python -m platformio run -e esp32s3_release -t upload
```

## Tài liệu API & Test mẫu
Xem bộ request mẫu tại [docs/api_examples.http](docs/api_examples.http).
