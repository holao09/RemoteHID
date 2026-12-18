#pragma once

#include <Arduino.h>
#include "types.h"

enum class ButtonEvent : uint8_t {
    NONE = 0,
    SHORT_PRESS,
    FACTORY_RESET
};

class SysIndicator {
public:
    void begin();
    void flashError(uint32_t durationMs = 600);
    void update(DeviceMode mode, UsbConnState usbState, TaskState taskState);
    ButtonEvent pollButton();

private:
    void setColor(uint8_t r, uint8_t g, uint8_t b);

    // LED state
    uint32_t errorFlashUntil_ = 0;
    uint32_t lastLedUpdate_   = 0;
    uint8_t  lastR_ = 255, lastG_ = 255, lastB_ = 255;

    // Button state
    bool     lastRawState_     = true;
    bool     stableState_      = true;
    uint32_t lastDebounceTime_ = 0;
    uint32_t pressStartTime_   = 0;
    bool     longPressFired_   = false;
};
