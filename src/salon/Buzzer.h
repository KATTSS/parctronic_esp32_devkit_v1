#pragma once
#include <Arduino.h>

class Buzzer
{
private:
    int buzzer_pin;
    int pwm_channel;      // канал LEDC
    bool is_active;       // true = активная пищалка, false = пассивная

public:
    Buzzer(int buzzer_pin, bool is_active = false);
    bool Initialize();
    void DistanceBuzz(float distance);
    void Beep(uint32_t freq_hz, uint32_t duration_ms);
    void Off();
};