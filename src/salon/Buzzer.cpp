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

void AlarmBuzzer::setLevel(uint8_t level, bool linkLost, uint32_t now, bool closeTargetReminder)
{
    if (level > Parktronic::MAX_WARNING_LEVEL)
        level = 0;
    if (level == level_ && linkLost == linkLost_ && closeTargetReminder == closeTargetReminder_)
        return;

    level_ = level;
    linkLost_ = linkLost;
    closeTargetReminder_ = closeTargetReminder;
    statusTone_ = StatusTone::None;
    cycleStartMs_ = now;
}

void AlarmBuzzer::setNormalOperation(bool normal, uint32_t now)
{
    if (normal == normal_)
        return;

    normal_ = normal;
    normalTonePending_ = normal;
    normalSinceMs_ = now;
    if (!normal && statusTone_ == StatusTone::Normal)
        statusTone_ = StatusTone::None;
}

void AlarmBuzzer::playStartupTone(uint32_t now)
{
    if (level_ == 0 && !linkLost_)
    {
        statusTone_ = StatusTone::Startup;
        normalTonePending_ = false;
        cycleStartMs_ = now;
    }
}

void AlarmBuzzer::update(uint32_t now)
{
    if (!ready_)
        return;

    if (normalTonePending_ && uint32_t(now - normalSinceMs_) >= 1000)
    {
        normalTonePending_ = false;
        statusTone_ = StatusTone::Normal;
        cycleStartMs_ = now;
    }

    constexpr uint16_t periods[] = {0, 800, 500, 300, 150, 0};
    const uint32_t elapsed = now - cycleStartMs_;
    bool sound = level_ == Parktronic::MAX_WARNING_LEVEL;

    if (sound && closeTargetReminder_ && !linkLost_)
    {
        const uint32_t phase = elapsed % 2000;
        sound = phase < 600 && phase % 200 < 70;
    }
    else if (!sound && linkLost_)
    {
        const uint32_t phase = elapsed % 3000;
        sound = phase < 70 || (phase >= 200 && phase < 270);
    }
    else if (!sound && level_ > 0)
        sound = elapsed % periods[level_] < 70;

    uint16_t frequency = sound ? 2200 : 0;
    if (statusTone_ != StatusTone::None)
    {
        const bool startup = statusTone_ == StatusTone::Startup;
        if (elapsed < (startup ? 100U : 80U))
            frequency = startup ? 2800 : 3200;
        else
            statusTone_ = StatusTone::None;
    }
    if (frequency != frequency_)
    {
        ledcWriteTone(pin_, frequency);
        frequency_ = frequency;
    }
}
