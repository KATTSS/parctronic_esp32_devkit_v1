#include "Buzzer.h"

// ESP32 Arduino Core 3.x использует новое API ledcAttach/ledcWriteTone
// Для Core 2.x используйте ledcSetup + ledcAttachPin

Buzzer::Buzzer(int buzzer_pin, bool is_active)
    : buzzer_pin(buzzer_pin), is_active(is_active)
{
    pinMode(buzzer_pin, OUTPUT);
    digitalWrite(buzzer_pin, LOW);

    if (!is_active)
    {
        // Пассивная пищалка — используем LEDC (PWM)
        ledcAttach(buzzer_pin, 2000, 10); // пин, базовая частота, разрядность
    }
}

bool Buzzer::Initialize()
{
    // Короткая индикация готовности: три пика
    Beep(2000, 150);
    delay(100);
    Beep(2500, 150);
    delay(100);
    Beep(3000, 150);
    return true;
}

void Buzzer::Beep(uint32_t freq_hz, uint32_t duration_ms)
{
    if (is_active)
    {
        digitalWrite(buzzer_pin, HIGH);
        delay(duration_ms);
        digitalWrite(buzzer_pin, LOW);
    }
    else
    {
        ledcWriteTone(buzzer_pin, freq_hz);
        delay(duration_ms);
        ledcWriteTone(buzzer_pin, 0);
    }
}

void Buzzer::DistanceBuzz(float distance)
{
    // Чем ближе объект — тем чаще писк
    // distance в см: 0..400 → интервал 1000..100 мс
    if (distance <= 0.0f)
        return;

    uint32_t duration = 50;
    if (distance < 20)
        Beep(3000, duration); // очень близко
    else if (distance < 50)
        Beep(2500, duration);
    else if (distance < 100)
        Beep(2000, duration);
    else if (distance < 200)
        Beep(1500, duration);
    else
        Beep(1000, duration);
}

void Buzzer::Off()
{
    if (is_active)
        digitalWrite(buzzer_pin, LOW);
    else
        ledcWriteTone(buzzer_pin, 0);
}