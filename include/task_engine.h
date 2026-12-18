#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "types.h"
#include "usb_hid_manager.h"

class TaskEngine {
public:
    void begin(UsbHidManager* hid);
    void tick();

    bool submitImmediate(const ImmediateCommand& cmd, String& outError, int& outHttpCode);
    bool startPeriodic(const PeriodicTaskConfig& cfg, String& outError);
    bool pause();
    bool resume();
    void stop();
    void emergencyRelease();

    TaskStatusSnapshot getStatus() const;
    bool getCurrentTaskConfig(PeriodicTaskConfig& outCfg) const;

    static bool validateSteps(const std::vector<ActionStep>& steps,
                              size_t maxSteps,
                              String& outError);

private:
    struct SequenceRunner {
        size_t   stepIdx      = 0;
        size_t   charIdx      = 0;
        bool     keysHeld     = false;
        bool     waiting      = false;
        uint32_t waitUntilMs  = 0;

        void reset() {
            stepIdx     = 0;
            charIdx     = 0;
            keysHeld    = false;
            waiting     = false;
            waitUntilMs = 0;
        }
    };

    enum class RunnerResult : uint8_t {
        IN_PROGRESS = 0,
        FINISHED,
        DISCONNECTED
    };

    RunnerResult tickRunner(const std::vector<ActionStep>& steps,
                            SequenceRunner& runner,
                            uint32_t now);
    static uint32_t randomInRange(uint32_t minMs, uint32_t maxMs);

    UsbHidManager*    hid_   = nullptr;
    SemaphoreHandle_t mutex_ = nullptr;

    TaskState          state_                       = TaskState::IDLE;
    bool               hasPeriodic_                 = false;
    PeriodicTaskConfig periodicCfg_;
    SequenceRunner     periodicRunner_;
    uint32_t           iteration_                   = 0;
    bool               inInterLoopWait_             = false;
    uint32_t           interLoopUntilMs_            = 0;
    bool               waitingForPc_                = false;

    ImmediateCommand   immediateCmd_;
    SequenceRunner     immediateRunner_;
    bool               resumePeriodicAfterImm_      = false;
    bool               keepPeriodicPausedAfterImm_  = false;

    String             lastError_;
};
