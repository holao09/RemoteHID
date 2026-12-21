#pragma once

#include <Arduino.h>

// ============================================================================
// Hardware Configuration (ESP32-S3 SuperMini)
// ============================================================================
#ifndef BOOT_BUTTON_PIN
#define BOOT_BUTTON_PIN 0
#endif

#ifndef RGB_LED_PIN
#define RGB_LED_PIN 48
#endif

#ifndef RGB_LED_ENABLED
#define RGB_LED_ENABLED 1
#endif

#ifndef REMOTEHID_DEBUG
#define REMOTEHID_DEBUG 1
#endif

#if REMOTEHID_DEBUG
#include <cstring>
#include <USBCDC.h>
extern USBCDC USBSerial;
#define LOG_PRINTF(fmt, ...) USBSerial.printf("[RemoteHID] " fmt "\n", ##__VA_ARGS__)
#define LOG_PRINTLN(msg)     USBSerial.println("[RemoteHID] " msg)
#else
#define LOG_PRINTF(fmt, ...) ((void)0)
#define LOG_PRINTLN(msg)     ((void)0)
#endif

// ============================================================================
// Display Language Selection (Compile-Time i18n)
// ============================================================================
#define LANG_VI 0
#define LANG_EN 1

#ifndef REMOTEHID_LANG
#define REMOTEHID_LANG LANG_VI
#endif

#if REMOTEHID_LANG == LANG_EN
constexpr const char* FW_LANG = "en";
#else
constexpr const char* FW_LANG = "vi";
#endif

// ============================================================================
// Firmware Metadata & Security
// ============================================================================
constexpr const char* FW_VERSION = "1.0.0";
constexpr const char* BOARD_NAME = "ESP32-S3-SuperMini";

// Fixed (Master) API Key — never changes across reboots or Wi-Fi resets.
// Can be overridden in platformio.ini via: -DSTATIC_API_KEY=\"your-fixed-key\"
#ifndef STATIC_API_KEY
#define STATIC_API_KEY "RemoteHID-Static-Key-2026"
#endif

// ============================================================================
// NVS Storage Configuration
// ============================================================================
constexpr const char* NVS_NAMESPACE = "remotehid";

// ============================================================================
// Wi-Fi & Setup Portal Configuration
// ============================================================================
constexpr const char* DEFAULT_AP_PREFIX     = "RemoteHID-";
constexpr const char* DEFAULT_AP_PASSWORD   = "12345678";
constexpr const char* DEFAULT_DEVICE_NAME   = "remotehid";
constexpr uint8_t     WIFI_MAX_RETRIES      = 3;
constexpr uint32_t    WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t    WIFI_RETRY_DELAY_MS   = 3000;
constexpr uint32_t    AP_AUTO_RETRY_IDLE_MS = 300000; // 5 minutes idle in AP -> retry saved Wi-Fi
constexpr uint16_t    HTTP_SERVER_PORT      = 80;
constexpr uint16_t    DNS_PORT              = 53;

// ============================================================================
// Task Engine & HID Limits
// ============================================================================
constexpr size_t   MAX_TASK_STEPS         = 100;
constexpr size_t   MAX_IMMEDIATE_STEPS    = 32;
constexpr size_t   MAX_KEYS_PER_STEP      = 6;
constexpr size_t   MAX_JSON_BODY_BYTES    = 16384;
constexpr uint32_t DEFAULT_KEY_HOLD_MS    = 50;
constexpr uint32_t DEFAULT_CHAR_DELAY_MIN = 40;
constexpr uint32_t DEFAULT_CHAR_DELAY_MAX = 120;
constexpr uint32_t MIN_SAFE_CHAR_DELAY_MS = 10;
constexpr uint32_t WAKEUP_POLL_TIMEOUT_MS = 5000;
constexpr uint32_t WAKEUP_POLL_INTERVAL_MS = 50;

// ============================================================================
// System Indicator & Button Timing
// ============================================================================
constexpr uint32_t BUTTON_DEBOUNCE_MS      = 40;
constexpr uint32_t BUTTON_FACTORY_RESET_MS = 5000;
constexpr uint8_t  LED_BRIGHTNESS          = 35; // Keep onboard WS2812 gentle on the eyes
