#include "Buzzer.h"
#include <Parktronic.h>

bool AlarmBuzzer::begin()
{
    pinMode(pin_, OUTPUT);
    digitalWrite(pin_, LOW);
    ready_ = ledcAttach(pin_, 2200, 10);
    if (ready_)
        ledcWriteTone(pin_, 0);
    return ready_;
}

void AlarmBuzzer::setLevel(uint8_t level, bool linkLost, uint32_t now)
{
    if (level > Parktronic::MAX_WARNING_LEVEL)
        level = 0;
    if (level == level_ && linkLost == linkLost_)
        return;

    level_ = level;
    linkLost_ = linkLost;
    cycleStartMs_ = now;
}

void AlarmBuzzer::update(uint32_t now)
{
    if (!ready_)
        return;

    constexpr uint16_t periods[] = {0, 800, 500, 300, 150, 0};
    const uint32_t elapsed = now - cycleStartMs_;
    bool sound = level_ == Parktronic::MAX_WARNING_LEVEL;

    if (!sound && linkLost_)
    {
        const uint32_t phase = elapsed % 3000;
        sound = phase < 70 || (phase >= 200 && phase < 270);
    }
    else if (!sound && level_ > 0)
        sound = elapsed % periods[level_] < 70;

    if (sound != sounding_)
    {
        ledcWriteTone(pin_, sound ? 2200 : 0);
        sounding_ = sound;
    }
}
