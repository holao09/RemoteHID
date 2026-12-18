#include "sys_indicator.h"
#include "config.h"

#if RGB_LED_ENABLED
#include <Adafruit_NeoPixel.h>
static Adafruit_NeoPixel g_pixel(1, RGB_LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

void SysIndicator::begin() {
    pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
#if RGB_LED_ENABLED
    g_pixel.begin();
    g_pixel.setBrightness(LED_BRIGHTNESS);
    g_pixel.clear();
    g_pixel.show();
#endif
}

void SysIndicator::flashError(uint32_t durationMs) {
    errorFlashUntil_ = millis() + durationMs;
}

void SysIndicator::setColor(uint8_t r, uint8_t g, uint8_t b) {
    if (r == lastR_ && g == lastG_ && b == lastB_) {
        return;
    }
    lastR_ = r;
    lastG_ = g;
    lastB_ = b;
#if RGB_LED_ENABLED
    g_pixel.setPixelColor(0, g_pixel.Color(r, g, b));
    g_pixel.show();
#endif
}

void SysIndicator::update(DeviceMode mode, UsbConnState usbState, TaskState taskState) {
    uint32_t now = millis();
    if (now - lastLedUpdate_ < 40) {
        return;
    }
    lastLedUpdate_ = now;

    // Error / Emergency stop red fast flash
    if (now < errorFlashUntil_) {
        bool on = ((now / 100) % 2) == 0;
        setColor(on ? 255 : 0, 0, 0);
        return;
    }

    switch (mode) {
        case DeviceMode::BOOT:
            setColor(255, 255, 255);
            break;

        case DeviceMode::SETUP_AP: {
            // Yellow fast blink (200ms)
            bool on = ((now / 200) % 2) == 0;
            setColor(on ? 255 : 0, on ? 180 : 0, 0);
            break;
        }

        case DeviceMode::WIFI_CONNECTING: {
            // Blue slow blink (1000ms)
            bool on = ((now / 500) % 2) == 0;
            setColor(0, 0, on ? 255 : 0);
            break;
        }

        case DeviceMode::RUN: {
            if (taskState == TaskState::RUNNING || taskState == TaskState::EXECUTING_IMMEDIATE) {
                // Purple blink (500ms) while active
                bool on = ((now / 250) % 2) == 0;
                setColor(on ? 180 : 30, 0, on ? 255 : 50);
            } else if (taskState == TaskState::PAUSED) {
                // Cyan slow pulse
                bool on = ((now / 600) % 2) == 0;
                setColor(0, on ? 200 : 20, on ? 255 : 30);
            } else if (usbState == UsbConnState::CONNECTED) {
                // Solid green: ready & connected to PC
                setColor(0, 220, 0);
            } else {
                // Orange double-blink every 2 seconds: Wi-Fi OK, PC USB disconnected/suspended
                uint32_t phase = now % 2000;
                bool on = (phase < 150) || (phase >= 300 && phase < 450);
                setColor(on ? 255 : 0, on ? 100 : 0, 0);
            }
            break;
        }
    }
}

ButtonEvent SysIndicator::pollButton() {
    uint32_t now = millis();
    bool raw = (digitalRead(BOOT_BUTTON_PIN) == HIGH);

    if (raw != lastRawState_) {
        lastDebounceTime_ = now;
        lastRawState_ = raw;
    }

    if ((now - lastDebounceTime_) >= BUTTON_DEBOUNCE_MS) {
        if (raw != stableState_) {
            stableState_ = raw;
            if (!stableState_) {
                // Pressed (active LOW)
                pressStartTime_ = now;
                longPressFired_ = false;
            } else {
                // Released
                if (!longPressFired_ && (now - pressStartTime_) < 1500) {
                    return ButtonEvent::SHORT_PRESS;
                }
            }
        }

        // Check long press while held
        if (!stableState_ && !longPressFired_ &&
            (now - pressStartTime_) >= BUTTON_FACTORY_RESET_MS) {
            longPressFired_ = true;
            return ButtonEvent::FACTORY_RESET;
        }
    }

    return ButtonEvent::NONE;
}
