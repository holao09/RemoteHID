#include "task_engine.h"
#include "config.h"
#include "i18n.h"
#include "key_mapper.h"

#include <esp_system.h>

void TaskEngine::begin(UsbHidManager* hid) {
    hid_   = hid;
    mutex_ = xSemaphoreCreateMutex();
}

uint32_t TaskEngine::randomInRange(uint32_t minMs, uint32_t maxMs) {
    if (maxMs <= minMs) {
        return minMs;
    }
    uint32_t span = maxMs - minMs + 1;
    return minMs + (esp_random() % span);
}

bool TaskEngine::validateSteps(const std::vector<ActionStep>& steps,
                               size_t maxSteps,
                               String& outError) {
    if (steps.empty()) {
        outError = Str::ERR_STEPS_EMPTY;
        return false;
    }
    if (steps.size() > maxSteps) {
        outError = String(Str::ERR_STEPS_LIMIT_PREFIX) + String(maxSteps) + Str::ERR_STEPS_LIMIT_SUFFIX;
        return false;
    }
    for (size_t i = 0; i < steps.size(); ++i) {
        const auto& s = steps[i];
        if (s.type == StepType::KEY) {
            if (s.keys.empty() || s.keys.size() > MAX_KEYS_PER_STEP) {
                outError = String(Str::ERR_STEP_PREFIX) + String(i) + Str::ERR_KEYS_RANGE_MID + String(MAX_KEYS_PER_STEP);
                return false;
            }
            std::vector<uint8_t> codes;
            String badKey;
            if (!KeyMapper::resolveKeyList(s.keys, codes, badKey)) {
                outError = String(Str::ERR_STEP_PREFIX) + String(i) + Str::ERR_UNSUPPORTED_KEY_MID + badKey + Str::ERR_QUOTE_SUFFIX;
                return false;
            }
        } else if (s.type == StepType::TEXT) {
            if (s.text.isEmpty()) {
                outError = String(Str::ERR_STEP_PREFIX) + String(i) + Str::ERR_TEXT_EMPTY_SUFFIX;
                return false;
            }
        }
    }
    return true;
}

bool TaskEngine::submitImmediate(const ImmediateCommand& cmd, String& outError, int& outHttpCode) {
    if (!validateSteps(cmd.steps, MAX_IMMEDIATE_STEPS, outError)) {
        outHttpCode = 400;
        return false;
    }
    if (!hid_ || !hid_->isConnected()) {
        outError    = Str::ERR_PC_USB_DISCONNECTED;
        outHttpCode = 503;
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);

    if (state_ == TaskState::EXECUTING_IMMEDIATE) {
        xSemaphoreGive(mutex_);
        outError    = Str::ERR_IMMEDIATE_BUSY;
        outHttpCode = 409;
        return false;
    }

    resumePeriodicAfterImm_     = false;
    keepPeriodicPausedAfterImm_ = false;

    if (hasPeriodic_ && state_ == TaskState::RUNNING) {
        if (cmd.conflict_policy == ConflictPolicy::REJECT) {
            xSemaphoreGive(mutex_);
            outError    = Str::ERR_PERIODIC_REJECT;
            outHttpCode = 409;
            return false;
        }
        // Always release any held keys before interrupting periodic task
        if (periodicRunner_.keysHeld) {
            hid_->releaseAll();
            periodicRunner_.keysHeld = false;
            periodicRunner_.waiting  = false;
            periodicRunner_.stepIdx++;
        }
        if (cmd.conflict_policy == ConflictPolicy::OVERRIDE) {
            hasPeriodic_ = false;
            periodicCfg_ = PeriodicTaskConfig{};
            periodicRunner_.reset();
            inInterLoopWait_ = false;
        } else {
            // PAUSE_AND_RESUME
            resumePeriodicAfterImm_ = true;
        }
    } else if (hasPeriodic_ && state_ == TaskState::PAUSED) {
        if (cmd.conflict_policy == ConflictPolicy::OVERRIDE) {
            hasPeriodic_ = false;
            periodicCfg_ = PeriodicTaskConfig{};
            periodicRunner_.reset();
            inInterLoopWait_ = false;
        } else {
            keepPeriodicPausedAfterImm_ = true;
        }
    }

    immediateCmd_ = cmd;
    immediateRunner_.reset();
    state_     = TaskState::EXECUTING_IMMEDIATE;
    lastError_ = "";

    xSemaphoreGive(mutex_);
    outHttpCode = 200;
    LOG_PRINTF("Accepted immediate command (%u steps)", static_cast<unsigned>(cmd.steps.size()));
    return true;
}

bool TaskEngine::startPeriodic(const PeriodicTaskConfig& cfg, String& outError) {
    if (!validateSteps(cfg.steps, MAX_TASK_STEPS, outError)) {
        return false;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);

    if (hid_) {
        hid_->releaseAll();
    }

    periodicCfg_                = cfg;
    hasPeriodic_                = true;
    periodicRunner_.reset();
    iteration_                  = 0;
    waitingForPc_               = false;
    resumePeriodicAfterImm_     = false;
    keepPeriodicPausedAfterImm_ = false;
    lastError_                  = "";

    if (cfg.start_delay_ms > 0) {
        inInterLoopWait_  = true;
        interLoopUntilMs_ = millis() + cfg.start_delay_ms;
    } else {
        inInterLoopWait_  = false;
    }

    state_ = TaskState::RUNNING;
    xSemaphoreGive(mutex_);

    LOG_PRINTF("Started periodic task '%s' (id='%s', steps=%u, repeat=%u)",
               cfg.name.c_str(), cfg.task_id.c_str(),
               static_cast<unsigned>(cfg.steps.size()),
               static_cast<unsigned>(cfg.repeat_count));
    return true;
}

bool TaskEngine::pause() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    bool ok = false;
    if (hasPeriodic_ && state_ == TaskState::RUNNING) {
        if (hid_) {
            hid_->releaseAll();
        }
        if (periodicRunner_.keysHeld) {
            periodicRunner_.keysHeld = false;
            periodicRunner_.waiting  = false;
            periodicRunner_.stepIdx++;
        }
        state_ = TaskState::PAUSED;
        ok     = true;
        LOG_PRINTLN("Periodic task paused");
    }
    xSemaphoreGive(mutex_);
    return ok;
}

bool TaskEngine::resume() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    bool ok = false;
    if (hasPeriodic_ && state_ == TaskState::PAUSED) {
        state_ = TaskState::RUNNING;
        ok     = true;
        LOG_PRINTLN("Periodic task resumed");
    }
    xSemaphoreGive(mutex_);
    return ok;
}

void TaskEngine::stop() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (hid_) {
        hid_->releaseAll();
    }
    state_                      = TaskState::IDLE;
    hasPeriodic_                = false;
    periodicCfg_                = PeriodicTaskConfig{};
    periodicRunner_.reset();
    immediateRunner_.reset();
    iteration_                  = 0;
    inInterLoopWait_            = false;
    waitingForPc_               = false;
    resumePeriodicAfterImm_     = false;
    keepPeriodicPausedAfterImm_ = false;
    xSemaphoreGive(mutex_);
    LOG_PRINTLN("All tasks stopped & keys released");
}

void TaskEngine::emergencyRelease() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (hid_) {
        hid_->releaseAll();
    }
    xSemaphoreGive(mutex_);
    LOG_PRINTLN("Emergency HID releaseAll() executed");
}

TaskEngine::RunnerResult TaskEngine::tickRunner(const std::vector<ActionStep>& steps,
                                                SequenceRunner& runner,
                                                uint32_t now) {
    if (runner.waiting) {
        if (static_cast<int32_t>(now - runner.waitUntilMs) < 0) {
            return RunnerResult::IN_PROGRESS;
        }
        runner.waiting = false;
        if (runner.keysHeld) {
            hid_->releaseAll();
            runner.keysHeld = false;
            runner.stepIdx++;
        }
    }

    if (runner.stepIdx >= steps.size()) {
        return RunnerResult::FINISHED;
    }

    const ActionStep& step = steps[runner.stepIdx];

    switch (step.type) {
        case StepType::DELAY: {
            uint32_t d = randomInRange(step.delay_min_ms, step.delay_max_ms);
            runner.stepIdx++;
            if (d > 0) {
                runner.waiting     = true;
                runner.waitUntilMs = now + d;
            }
            return RunnerResult::IN_PROGRESS;
        }

        case StepType::KEY: {
            if (!hid_->isConnected()) {
                return RunnerResult::DISCONNECTED;
            }
            std::vector<uint8_t> codes;
            String badKey;
            if (!KeyMapper::resolveKeyList(step.keys, codes, badKey)) {
                lastError_ = "Invalid key: " + badKey;
                runner.stepIdx++;
                return RunnerResult::IN_PROGRESS;
            }
            if (!hid_->pressKeys(codes)) {
                return RunnerResult::DISCONNECTED;
            }
            uint32_t hold      = step.hold_ms > 0 ? step.hold_ms : DEFAULT_KEY_HOLD_MS;
            runner.keysHeld    = true;
            runner.waiting     = true;
            runner.waitUntilMs = now + hold;
            return RunnerResult::IN_PROGRESS;
        }

        case StepType::TEXT: {
            if (runner.charIdx >= step.text.length()) {
                runner.charIdx = 0;
                runner.stepIdx++;
                return RunnerResult::IN_PROGRESS;
            }
            if (!hid_->isConnected()) {
                return RunnerResult::DISCONNECTED;
            }
            char c = step.text.charAt(runner.charIdx);
            if (!hid_->typeChar(c)) {
                return RunnerResult::DISCONNECTED;
            }
            runner.charIdx++;

            uint32_t minD = max<uint32_t>(MIN_SAFE_CHAR_DELAY_MS, step.delay_min_ms);
            uint32_t maxD = max<uint32_t>(minD, step.delay_max_ms);
            uint32_t d    = randomInRange(minD, maxD);

            runner.waiting     = true;
            runner.waitUntilMs = now + d;
            if (runner.charIdx >= step.text.length()) {
                runner.charIdx = 0;
                runner.stepIdx++;
            }
            return RunnerResult::IN_PROGRESS;
        }
    }

    return RunnerResult::FINISHED;
}

void TaskEngine::tick() {
    if (!mutex_ || !hid_) {
        return;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    uint32_t now = millis();

    if (state_ == TaskState::EXECUTING_IMMEDIATE) {
        RunnerResult res = tickRunner(immediateCmd_.steps, immediateRunner_, now);
        if (res == RunnerResult::DISCONNECTED) {
            hid_->releaseAll();
            lastError_ = "USB disconnected during immediate command";
            immediateRunner_.reset();
            if (resumePeriodicAfterImm_ && hasPeriodic_) {
                state_ = TaskState::RUNNING;
            } else if (keepPeriodicPausedAfterImm_ && hasPeriodic_) {
                state_ = TaskState::PAUSED;
            } else {
                state_ = TaskState::IDLE;
            }
            resumePeriodicAfterImm_     = false;
            keepPeriodicPausedAfterImm_ = false;
        } else if (res == RunnerResult::FINISHED) {
            immediateRunner_.reset();
            if (resumePeriodicAfterImm_ && hasPeriodic_) {
                state_ = TaskState::RUNNING;
            } else if (keepPeriodicPausedAfterImm_ && hasPeriodic_) {
                state_ = TaskState::PAUSED;
            } else {
                state_ = TaskState::IDLE;
            }
            resumePeriodicAfterImm_     = false;
            keepPeriodicPausedAfterImm_ = false;
        }
        xSemaphoreGive(mutex_);
        return;
    }

    if (state_ == TaskState::RUNNING && hasPeriodic_) {
        if (periodicCfg_.pause_on_disconnect && !hid_->isConnected()) {
            if (!waitingForPc_) {
                hid_->releaseAll();
                if (periodicRunner_.keysHeld) {
                    periodicRunner_.keysHeld = false;
                    periodicRunner_.waiting  = false;
                }
                waitingForPc_ = true;
                LOG_PRINTLN("PC disconnected -> periodic task waiting for reconnect");
            }
            xSemaphoreGive(mutex_);
            return;
        }

        if (waitingForPc_) {
            waitingForPc_ = false;
            LOG_PRINTLN("PC reconnected -> periodic task continuing");
        }

        if (inInterLoopWait_) {
            if (static_cast<int32_t>(now - interLoopUntilMs_) >= 0) {
                inInterLoopWait_ = false;
            } else {
                xSemaphoreGive(mutex_);
                return;
            }
        }

        RunnerResult res = tickRunner(periodicCfg_.steps, periodicRunner_, now);
        if (res == RunnerResult::DISCONNECTED) {
            hid_->releaseAll();
            waitingForPc_ = true;
        } else if (res == RunnerResult::FINISHED) {
            iteration_++;
            periodicRunner_.reset();

            if (periodicCfg_.repeat_count > 0 && iteration_ >= periodicCfg_.repeat_count) {
                LOG_PRINTF("Periodic task '%s' completed %u iterations",
                           periodicCfg_.task_id.c_str(), static_cast<unsigned>(iteration_));
                state_       = TaskState::IDLE;
                hasPeriodic_ = false;
            } else {
                uint32_t loopDelay = randomInRange(periodicCfg_.loop_delay_min_ms,
                                                   periodicCfg_.loop_delay_max_ms);
                inInterLoopWait_   = true;
                interLoopUntilMs_  = now + loopDelay;
            }
        }
    }

    xSemaphoreGive(mutex_);
}

TaskStatusSnapshot TaskEngine::getStatus() const {
    TaskStatusSnapshot snap;
    if (!mutex_) {
        return snap;
    }

    xSemaphoreTake(mutex_, portMAX_DELAY);
    uint32_t now = millis();

    snap.state          = state_;
    snap.waiting_for_pc = waitingForPc_;
    snap.last_error     = lastError_;

    if (state_ == TaskState::EXECUTING_IMMEDIATE) {
        snap.task_id      = "immediate";
        snap.name         = "Immediate Command";
        snap.current_step = immediateRunner_.stepIdx;
        snap.total_steps  = immediateCmd_.steps.size();
        snap.iteration    = 1;
        snap.repeat_count = 1;
        if (immediateRunner_.waiting && static_cast<int32_t>(immediateRunner_.waitUntilMs - now) > 0) {
            snap.next_action_in_ms = immediateRunner_.waitUntilMs - now;
        }
    } else if (hasPeriodic_) {
        snap.task_id      = periodicCfg_.task_id;
        snap.name         = periodicCfg_.name;
        snap.current_step = periodicRunner_.stepIdx;
        snap.total_steps  = periodicCfg_.steps.size();
        snap.iteration    = iteration_;
        snap.repeat_count = periodicCfg_.repeat_count;

        if (state_ == TaskState::RUNNING && !waitingForPc_) {
            if (inInterLoopWait_ && static_cast<int32_t>(interLoopUntilMs_ - now) > 0) {
                snap.next_action_in_ms = interLoopUntilMs_ - now;
            } else if (periodicRunner_.waiting && static_cast<int32_t>(periodicRunner_.waitUntilMs - now) > 0) {
                snap.next_action_in_ms = periodicRunner_.waitUntilMs - now;
            }
        }
    }

    xSemaphoreGive(mutex_);
    return snap;
}

bool TaskEngine::getCurrentTaskConfig(PeriodicTaskConfig& outCfg) const {
    if (!mutex_) {
        return false;
    }
    xSemaphoreTake(mutex_, portMAX_DELAY);
    bool has = hasPeriodic_;
    if (has) {
        outCfg = periodicCfg_;
    }
    xSemaphoreGive(mutex_);
    return has;
}
