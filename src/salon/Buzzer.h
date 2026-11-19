#pragma once

#include <Arduino.h>

class AlarmBuzzer
{
public:
    explicit AlarmBuzzer(uint8_t pin) : pin_(pin) {}
    bool begin();
    void setLevel(uint8_t level, bool linkLost, uint32_t now);
    void update(uint32_t now);

private:
    uint8_t pin_;
    uint8_t level_ = 0;
    bool linkLost_ = false;
    bool ready_ = false;
    bool sounding_ = false;
    uint32_t cycleStartMs_ = 0;
};
