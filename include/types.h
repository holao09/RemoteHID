#pragma once

#include <Arduino.h>
#include <vector>

enum class DeviceMode : uint8_t {
    BOOT = 0,
    WIFI_CONNECTING,
    SETUP_AP,
    RUN
};

enum class UsbConnState : uint8_t {
    DISCONNECTED = 0,
    CONNECTED,
    SUSPENDED
};

enum class StepType : uint8_t {
    TEXT = 0,
    KEY,
    DELAY
};

enum class ConflictPolicy : uint8_t {
    PAUSE_AND_RESUME = 0,
    REJECT,
    OVERRIDE
};

enum class TaskState : uint8_t {
    IDLE = 0,
    RUNNING,
    PAUSED,
    EXECUTING_IMMEDIATE
};

struct DeviceConfig {
    String wifi_ssid;
    String wifi_password;
    String device_name;
    String api_key;
    bool   configured = false;
};

struct ActionStep {
    StepType            type = StepType::DELAY;
    String              text;                  // For TEXT
    std::vector<String> keys;                  // For KEY (e.g. ["CTRL", "S"])
    uint32_t            hold_ms = 50;          // For KEY
    uint32_t            delay_min_ms = 40;     // For DELAY or TEXT char delay min
    uint32_t            delay_max_ms = 120;    // For DELAY or TEXT char delay max
};

struct PeriodicTaskConfig {
    String                  task_id;
    String                  name;
    uint32_t                repeat_count = 0;        // 0 = infinite
    uint32_t                start_delay_ms = 0;
    uint32_t                loop_delay_min_ms = 1000;
    uint32_t                loop_delay_max_ms = 1000;
    bool                    pause_on_disconnect = true;
    std::vector<ActionStep> steps;
};

struct ImmediateCommand {
    ConflictPolicy          conflict_policy = ConflictPolicy::PAUSE_AND_RESUME;
    std::vector<ActionStep> steps;
};

struct TaskStatusSnapshot {
    TaskState state = TaskState::IDLE;
    String    task_id;
    String    name;
    size_t    current_step = 0;
    size_t    total_steps = 0;
    uint32_t  iteration = 0;
    uint32_t  repeat_count = 0;
    uint32_t  next_action_in_ms = 0;
    bool      waiting_for_pc = false;
    String    last_error;
};

struct UsbStatusSnapshot {
    UsbConnState state = UsbConnState::DISCONNECTED;
    bool         mounted = false;
    bool         suspended = false;
    bool         hw_suspended = false;
    bool         hid_ready = false;
    bool         remote_wakeup_enabled = false;
    const char*  last_event = "NONE";
};

inline const char* deviceModeToString(DeviceMode m) {
    switch (m) {
        case DeviceMode::BOOT:            return "BOOT";
        case DeviceMode::WIFI_CONNECTING: return "WIFI_CONNECTING";
        case DeviceMode::SETUP_AP:        return "SETUP_AP";
        case DeviceMode::RUN:             return "RUN";
        default:                          return "UNKNOWN";
    }
}

inline const char* usbStateToString(UsbConnState s) {
    switch (s) {
        case UsbConnState::CONNECTED:    return "CONNECTED";
        case UsbConnState::SUSPENDED:    return "SUSPENDED";
        case UsbConnState::DISCONNECTED:
        default:                         return "DISCONNECTED";
    }
}

inline const char* taskStateToString(TaskState s) {
    switch (s) {
        case TaskState::IDLE:                return "IDLE";
        case TaskState::RUNNING:             return "RUNNING";
        case TaskState::PAUSED:              return "PAUSED";
        case TaskState::EXECUTING_IMMEDIATE: return "EXECUTING_IMMEDIATE";
        default:                             return "UNKNOWN";
    }
}
