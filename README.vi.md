<p align="center">
  <a href="README.md"><img src="https://img.shields.io/badge/Language-English-334155?style=for-the-badge" alt="English"></a>
  <a href="README.vi.md"><img src="https://img.shields.io/badge/Ng%C3%B4n%20ng%E1%BB%AF-Ti%E1%BA%BFng%20Vi%E1%BB%87t-0284c7?style=for-the-badge" alt="Tiếng Việt"></a>
</p>

# RemoteHID — Thiết bị giả lập bàn phím USB từ xa (ESP32-S3 SuperMini)

Thiết bị phần cứng giả lập **bàn phím USB có dây & điều khiển nguồn PC (Native USB HID qua TinyUSB)** chạy trên **ESP32-S3 SuperMini**, hỗ trợ cấu hình Wi-Fi lần đầu qua Captive Portal và điều khiển từ xa qua **REST API / Web Dashboard nhúng sẵn**.

---

## Tính năng chính

- **Native USB HID Keyboard + System Control (Plug & Play):**
  - Cắm thẳng vào máy tính nhận ngay như 1 thiết bị USB HID duy nhất dòng `100mA` (`VID 0x303A / PID 0x8202` ở bản `release`), tuân thủ chuẩn USB 2.0 (STALL `GET_DESCRIPTOR(BOS)` với `bcdUSB 0x0200`).
  - Hoạt động xuyên suốt từ BIOS, màn hình khóa cho đến Windows / macOS / Linux mà không cần cài bất kỳ driver hay phần mềm nào trên PC.
- **Chế độ Setup (`SETUP_AP` & Captive Portal):**
  - Lần đầu khởi động (hoặc khi kết nối Wi-Fi thất bại **3 lần liên tiếp**), thiết bị tự phát Wi-Fi `RemoteHID-XXXX` (mật khẩu mặc định `12345678`) kèm **Captive Portal** tại `http://192.168.4.1`.
  - Quét mạng Wi-Fi xung quanh, kiểm tra kết nối trực tiếp ở chế độ `AP+STA` trước khi lưu vào **NVS Flash**, trả về IP LAN và cả 2 API Key.
  - Chống rớt AP vĩnh viễn khi cúp điện: không xóa cấu hình cũ khi fallback; nếu ở AP quá 5 phút không ai truy cập, tự thử kết nối lại Wi-Fi đã lưu.
- **Chế độ Run (`RUN`) — Điều khiển & Tự động hóa:**
  - **Giám sát trạng thái trực tiếp:** Trạng thái kết nối USB với PC (`CONNECTED` / `SUSPENDED` / `DISCONNECTED` kết hợp TinyUSB và thanh ghi phần cứng `USB0.dsts`), Wi-Fi RSSI, IP, uptime, RAM trống và tiến độ tác vụ đang chạy.
  - **Mệnh lệnh trực tiếp (Immediate — 1 lần):** Gửi phím đơn, tổ hợp phím (`CTRL+C`, `ALT+TAB`, `WIN+L`, `F1–F12`...), gõ chuỗi văn bản với độ trễ ngẫu nhiên giống người thật, hỗ trợ `conflict_policy` (`pause_and_resume`, `reject`, `override`).
  - **Tác vụ tự động lặp theo chu kỳ (Periodic Task):** Chạy kịch bản nhiều bước với độ trễ ngẫu nhiên giữa từng phím và từng chu kỳ lặp, hỗ trợ `start / pause / resume / stop`, `pause_on_disconnect` và nhả toàn bộ phím khẩn cấp `releaseAll()`.
  - **Điều khiển nguồn PC (Sleep & Wakeup):**
    - **Ngủ PC (`Sleep`):** Gửi mã chuẩn **USB HID System Control — System Sleep (`Usage 0x82` / `SYSTEM_CONTROL_STANDBY`)** và polling tối đa 5 giây để xác nhận PC đã vào `SUSPENDED`.
    - **Đánh thức PC (`Wakeup`):** Hỗ trợ cả ngủ sâu S3 (`tud_remote_wakeup` / xung phần cứng `dcd_remote_wakeup` + tự động reset DWC2 nối lại USB sau khi PC thức) lẫn tắt màn hình / Modern Standby (nhịp phím `Left Shift`), polling tối đa 5 giây.
    - **Kết nối lại USB an toàn:** Reset lõi USB DWC2 không cần reboot Wi-Fi; tự động khóa khi PC đang `SUSPENDED` để không làm mất quyền S3 Remote Wakeup.
- **Bảo mật 2 API Key song song (`X-API-Key` hoặc `Authorization: Bearer`):**
  - **Static Key (cố định):** Mặc định `RemoteHID-Static-Key-2026` (đổi trong [include/config.h](include/config.h) hoặc build flag `-DSTATIC_API_KEY`). Không bao giờ đổi khi reboot hay reset Wi-Fi.
  - **Random Key (ngẫu nhiên):** Tự sinh 24 ký tự hex bằng bộ RNG phần cứng (`esp_random()`), lưu trong NVS Flash và đổi mới bất cứ lúc nào qua `POST /api/v1/system/rotate-key` hoặc nút **Đổi Random Key**.
- **Web Dashboard nhúng sẵn (tiếng Việt có dấu):** Truy cập tại `http://<IP>/` hoặc `http://remotehid.local/`.

---

## Đèn LED trạng thái & Nút nhấn `BOOT`

- **LED RGB WS2812 trên mạch** (`GPIO48` trên SuperMini / `GPIO21` trên ESP32-S3 Zero):
  | Tín hiệu LED | Ý nghĩa |
  | :--- | :--- |
  | **Vàng nháy nhanh** | Chế độ `SETUP_AP` (đang chờ cấu hình Wi-Fi) |
  | **Xanh dương nháy chậm** | Đang thử kết nối Wi-Fi (`WIFI_CONNECTING`, tối đa 3 lần) |
  | **Xanh lá sáng tĩnh** | Chế độ `RUN` — Wi-Fi OK & PC USB `CONNECTED` |
  | **Cam nháy kép** | Chế độ `RUN` — Wi-Fi OK, PC USB đang `SUSPENDED` hoặc `DISCONNECTED` |
  | **Tím nháy đều** | Đang thực thi lệnh trực tiếp hoặc Periodic Task |
  | **Xanh ngọc (Cyan) nháy chậm** | Periodic Task đang `PAUSED` |
  | **Đỏ chớp nhanh** | Emergency Stop / Factory Reset |

- **Nút `BOOT` (`GPIO0`):**
  - **Nhấn nhanh 1 lần:** Emergency Stop (dừng toàn bộ task và nhả hết phím ngay lập tức).
  - **Nhấn giữ 5 giây:** Xóa Wi-Fi và đưa thiết bị về `SETUP_AP`.

---

## Danh sách REST API v1

Mọi endpoint `/api/v1/*` yêu cầu header `X-API-Key: <Static hoặc Random Key>` (hoặc `Authorization: Bearer <Key>`).

| Method | Endpoint | Chức năng |
| :--- | :--- | :--- |
| `GET` | `/api/v1/status` | Trạng thái thiết bị, Wi-Fi, USB PC và tác vụ đang chạy |
| `POST` | `/api/v1/cmd/immediate` | Gửi lệnh trực tiếp thực hiện 1 lần |
| `POST` | `/api/v1/task/start` | Khởi chạy tác vụ tự động lặp theo chu kỳ |
| `GET` | `/api/v1/task` | Xem chi tiết tiến độ & cấu hình tác vụ hiện tại |
| `POST` | `/api/v1/task/pause` | Tạm dừng tác vụ lặp (nhả toàn bộ phím đang giữ) |
| `POST` | `/api/v1/task/resume` | Tiếp tục tác vụ đang tạm dừng |
| `POST` | `/api/v1/task/stop` | Dừng hẳn tác vụ và nhả toàn bộ phím |
| `POST` | `/api/v1/hid/release-all` | Nhả khẩn cấp toàn bộ phím HID (chống kẹt phím) |
| `POST` | `/api/v1/hid/wakeup` | Đánh thức PC (S3 Remote Wakeup / bật màn hình, polling tối đa 5s) |
| `POST` | `/api/v1/hid/sleep` | Yêu cầu PC ngủ qua mã HID System Sleep `0x82` (polling tối đa 5s) |
| `POST` | `/api/v1/hid/reconnect` | Reset lõi USB DWC2 (chặn khi đang `SUSPENDED`, trừ `?force=1`) |
| `POST` | `/api/v1/system/rotate-key` | Tạo mới Random API Key (Static Key giữ nguyên) |
| `POST` | `/api/v1/system/reboot` | Khởi động lại thiết bị |
| `POST` | `/api/v1/system/reset-wifi` | Xóa cấu hình Wi-Fi và chuyển về `SETUP_AP` |

Xem bộ request JSON mẫu tại [docs/api_examples.http](docs/api_examples.http).

---

## Hướng dẫn Build & Nạp Firmware (PlatformIO)

Ngôn ngữ hiển thị của firmware (Web Setup Portal, Bảng điều khiển và toàn bộ thông báo REST API) được chọn ngay ở **thời điểm biên dịch** qua cờ `REMOTEHID_LANG` (`LANG_VI` hoặc `LANG_EN` trong [include/i18n.h](include/i18n.h) và [include/web_pages.h](include/web_pages.h)) — chỉ nạp đúng 1 ngôn ngữ nên không tốn thêm Flash/RAM.

Các môi trường build trong [platformio.ini](platformio.ini):
- `esp32s3_release` *(Tiếng Việt)* / `esp32s3_release_en` *(Tiếng Anh)*: **Thuần USB HID** (Keyboard + System Control, tắt cổng COM ảo — khuyên dùng thực tế & tối ưu cho S3 Sleep/Wake). *Khi nạp lại code, giữ nút `BOOT` lúc cắm cáp USB để vào Download Mode.*
- `esp32s3_dev` *(Tiếng Việt)* / `esp32s3_dev_en` *(Tiếng Anh)*: **Composite USB** (HID + cổng COM Serial debug). Gõ `info` trên Serial Monitor (115200 baud) để in IP và cả 2 API Key.
- `esp32s3_zero` *(Tiếng Việt)* / `esp32s3_zero_en` *(Tiếng Anh)*: Dành cho Waveshare ESP32-S3 Zero (`RGB_LED_PIN = 21`, bản dev).

```powershell
# Biên dịch & nạp bản release Tiếng Việt (giữ nút BOOT lúc cắm USB)
python -m platformio run -e esp32s3_release -t upload

# Biên dịch & nạp bản release Tiếng Anh
python -m platformio run -e esp32s3_release_en -t upload

# Biên dịch & nạp bản dev có Serial debug (thêm _en cho bản Tiếng Anh)
python -m platformio run -e esp32s3_dev -t upload
python -m platformio device monitor -b 115200
```

> **Lưu ý sau khi nạp:** Bấm nút **`RST`** (hoặc rút cắm lại cáp USB) 1 lần sau khi `esptool` báo xong để ESP32-S3 thoát ROM Download Mode và khởi chạy RemoteHID.
