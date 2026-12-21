<p align="center">
  <a href="README.md"><img src="https://img.shields.io/badge/Language-English-0284c7?style=for-the-badge" alt="English"></a>
  <a href="README.vi.md"><img src="https://img.shields.io/badge/Ng%C3%B4n%20ng%E1%BB%AF-Ti%E1%BA%BFng%20Vi%E1%BB%87t-334155?style=for-the-badge" alt="Tiếng Việt"></a>
</p>

# RemoteHID — ESP32-S3 SuperMini Remote USB Keyboard

A hardware **Native USB HID Keyboard & System Power Controller** running on **ESP32-S3 SuperMini** (TinyUSB). Plug it directly into any PC as a standard Plug & Play USB keyboard (no PC software or drivers required), configure Wi-Fi via a built-in Captive Portal, and control keystrokes, periodic human-like typing macros, and PC Sleep/Wake remotely over a **REST API** or the **embedded Web Dashboard**.

---

## Key Features

- **Native USB HID Keyboard + System Control (Plug & Play):**
  - Enumerates as a single-interface 100mA USB HID device (`VID 0x303A / PID 0x8202` in `release`) with USB 2.0 compliance (stalls `GET_DESCRIPTOR(BOS)` for `bcdUSB 0x0200`).
  - Works across BIOS, OS lock screens, Windows, macOS, and Linux without installing any host software.
- **Setup Mode (`SETUP_AP` & Captive Portal):**
  - On first boot — or after **3 consecutive failed Wi-Fi connection attempts** — the board creates a Wi-Fi AP `RemoteHID-XXXX` (default password: `12345678`) with a Captive Portal at `http://192.168.4.1`.
  - Scans nearby Wi-Fi networks, tests credentials live in `AP+STA` mode before saving to **NVS Flash**, and displays the assigned LAN IP & API keys.
  - Power-outage safeguard: saved credentials are preserved on fallback; if no client uses the Setup Portal for 5 minutes, it automatically retries the saved Wi-Fi.
- **Run Mode (`RUN`) — Remote Control & Automation:**
  - **Live Status Telemetry:** Real-time USB host state (`CONNECTED` / `SUSPENDED` / `DISCONNECTED` via TinyUSB + hardware `USB0.dsts` suspend register), Wi-Fi RSSI, IP, uptime, free heap, and running task progress.
  - **Immediate Commands (One-shot):** Send single keys, modifier hotkeys (`CTRL+C`, `ALT+TAB`, `WIN+L`, `F1–F12`, etc.), human-like text typing with random inter-key jitter, or multi-step sequences with configurable `conflict_policy` (`pause_and_resume`, `reject`, `override`).
  - **Periodic Tasks (Scheduled Macros):** Run multi-step sequences in fixed or randomized loop intervals to simulate natural typing, with `start / pause / resume / stop`, `pause_on_disconnect`, and emergency `releaseAll()`.
  - **PC Power Control (Sleep & Wakeup):**
    - **Sleep PC:** Sends standard **USB HID System Control — System Sleep (`Usage 0x82` / `SYSTEM_CONTROL_STANDBY`)** and polls up to 5 seconds for `SUSPENDED` confirmation.
    - **Wake PC:** Supports S3 Sleep (`tud_remote_wakeup` / hardware `dcd_remote_wakeup` + post-wake DWC2 auto-reconnect) and Modern Standby / Screen-Off (`Left Shift` nudge), polling up to 5 seconds for `CONNECTED`.
    - **Reconnect USB Safeguard:** Full DWC2 USB controller reset without rebooting Wi-Fi; automatically blocked while PC is `SUSPENDED` to preserve S3 Remote Wakeup authorization.
- **Dual API Key Security (`X-API-Key` or `Authorization: Bearer`):**
  - **Static Key (Fixed):** Default `RemoteHID-Static-Key-2026` (customizable in [include/config.h](include/config.h) or via `-DSTATIC_API_KEY`). Never changes across reboots or Wi-Fi resets.
  - **Random Key (Dynamic):** Hardware-RNG 24-char hex token stored in NVS Flash; rotatable anytime via `POST /api/v1/system/rotate-key` or the Dashboard button.
- **Embedded Web Dashboard:** Self-contained offline UI at `http://<ESP_IP>/` or `http://remotehid.local/`.

---

## LED Status & Physical Button (`BOOT`)

- **Onboard WS2812 RGB LED** (`GPIO48` on ESP32-S3 SuperMini / `GPIO21` on ESP32-S3 Zero):
  | LED Pattern | Meaning |
  | :--- | :--- |
  | **Yellow fast blink** | `SETUP_AP` mode (waiting for Wi-Fi configuration) |
  | **Blue slow blink** | Connecting to Wi-Fi (`WIFI_CONNECTING`, up to 3 attempts) |
  | **Solid Green** | `RUN` mode — Wi-Fi OK & PC USB `CONNECTED` |
  | **Orange double-blink** | `RUN` mode — Wi-Fi OK, PC USB `SUSPENDED` or `DISCONNECTED` |
  | **Purple blink** | Executing Immediate Command or Periodic Task |
  | **Cyan slow blink** | Periodic Task `PAUSED` |
  | **Red fast flash** | Emergency Stop / Factory Reset triggered |

- **`BOOT` Button (`GPIO0`):**
  - **Short press:** Emergency Stop (immediately stops all tasks and releases all pressed keys).
  - **Hold 5 seconds:** Factory Reset Wi-Fi credentials and enter `SETUP_AP` mode.

---

## REST API v1 Endpoints

All `/api/v1/*` endpoints require header `X-API-Key: <Static or Random Key>` (or `Authorization: Bearer <Key>`).

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/api/v1/status` | Device, network, USB PC connection, and task telemetry |
| `POST` | `/api/v1/cmd/immediate` | Execute a one-shot key, hotkey, text, or step sequence |
| `POST` | `/api/v1/task/start` | Start a repeating periodic macro task |
| `GET` | `/api/v1/task` | Get current periodic task status & config |
| `POST` | `/api/v1/task/pause` | Pause running periodic task (releases held keys) |
| `POST` | `/api/v1/task/resume` | Resume paused periodic task |
| `POST` | `/api/v1/task/stop` | Stop active task & release all keys |
| `POST` | `/api/v1/hid/release-all` | Emergency release of all pressed HID keys |
| `POST` | `/api/v1/hid/wakeup` | Wake PC (S3 Remote Wakeup / Screen nudge, polls up to 5s) |
| `POST` | `/api/v1/hid/sleep` | Request PC Sleep via HID System Control `0x82` (polls up to 5s) |
| `POST` | `/api/v1/hid/reconnect` | Reset DWC2 USB controller (blocked while `SUSPENDED` unless `?force=1`) |
| `POST` | `/api/v1/system/rotate-key` | Generate a new Random API Key (Static Key unchanged) |
| `POST` | `/api/v1/system/reboot` | Reboot the ESP32-S3 |
| `POST` | `/api/v1/system/reset-wifi` | Clear saved Wi-Fi and switch to `SETUP_AP` |

See ready-to-run JSON request examples in [docs/api_examples.http](docs/api_examples.http).

---

## Build & Flash Instructions (PlatformIO)

Firmware display language (Web Setup Portal, Dashboard UI, and all REST API messages) is selected at **compile time** via `REMOTEHID_LANG` (`LANG_VI` or `LANG_EN` in [include/i18n.h](include/i18n.h) and [include/web_pages.h](include/web_pages.h)) with zero extra Flash/RAM overhead.

Build profiles defined in [platformio.ini](platformio.ini):
- `esp32s3_release` *(Vietnamese)* / `esp32s3_release_en` *(English)*: **Pure USB HID** (Keyboard + System Control, no virtual COM port — recommended for daily use & S3 Sleep/Wake). *Hold `BOOT` while plugging USB to enter Download Mode for future flashing.*
- `esp32s3_dev` *(Vietnamese)* / `esp32s3_dev_en` *(English)*: **Composite USB** (HID + USB CDC Serial debug). Send `info` over Serial Monitor (115200 baud) to print current IP and both API keys.
- `esp32s3_zero` *(Vietnamese)* / `esp32s3_zero_en` *(English)*: Waveshare ESP32-S3 Zero variant (`RGB_LED_PIN = 21`, dev mode).

```powershell
# Build & flash English release firmware
python -m platformio run -e esp32s3_release_en -t upload

# Build & flash Vietnamese release firmware
python -m platformio run -e esp32s3_release -t upload

# Build & flash dev firmware with Serial debug (append _en for English)
python -m platformio run -e esp32s3_dev_en -t upload
python -m platformio device monitor -b 115200
```

> **Note after flashing:** Press **`RST`** (or unplug & replug USB) once after `esptool` finishes so ESP32-S3 exits ROM Download Mode and boots into RemoteHID.
