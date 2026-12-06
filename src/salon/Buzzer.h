#pragma once

#include <Arduino.h>

class AlarmBuzzer
{
public:
    explicit AlarmBuzzer(uint8_t pin) : pin_(pin) {}
    bool begin();
    void setLevel(uint8_t level, bool linkLost, uint32_t now, bool closeTargetReminder = false);
    void setNormalOperation(bool normal, uint32_t now);
    void playStartupTone(uint32_t now);
    void update(uint32_t now);
    uint16_t frequencyHz() const { return frequency_; }

private:
    enum class StatusTone { None, Startup, Normal };

    uint8_t pin_;
    uint8_t level_ = 0;
    bool linkLost_ = false;
    bool closeTargetReminder_ = false;
    bool ready_ = false;
    bool normal_ = false;
    bool normalTonePending_ = false;
    StatusTone statusTone_ = StatusTone::None;
    uint16_t frequency_ = 0;
    uint32_t cycleStartMs_ = 0;
    uint32_t normalSinceMs_ = 0;
};
