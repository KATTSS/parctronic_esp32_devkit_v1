#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Parktronic
{
    constexpr uint8_t NO_ECHO_LIMIT = 3;
    constexpr uint32_t LED_HALF_PERIOD_MS = 250;

    constexpr size_t SENSOR_COUNT = 6;
    constexpr uint32_t SENSOR_SLOT_MS = 100;
    constexpr uint32_t STALE_AFTER_MS = SENSOR_SLOT_MS * SENSOR_COUNT * 2;
    constexpr uint32_t LINK_TIMEOUT_MS = 2000;
    constexpr uint32_t ECHO_TIMEOUT_US = 30000;
    constexpr uint16_t MIN_DISTANCE_CM = 20;
    constexpr uint16_t MAX_DISTANCE_CM = 400;
    constexpr uint8_t MAX_WARNING_LEVEL = 5;

    enum class ReadingState : uint8_t
    {
        NOT_MEASURED,
        VALID,
        NO_ECHO,
        OUT_OF_RANGE
    };

    inline uint8_t levelForDistance(uint16_t cm)
    {
        constexpr uint16_t limits[] = {150, 100, 70, 50, 35};
        uint8_t level = 0;
        while (level < MAX_WARNING_LEVEL && cm <= limits[level])
            ++level;
        return level;
    }

    struct SensorState
    {
        ReadingState state = ReadingState::NOT_MEASURED;
        uint16_t distanceCm = 0;
        uint16_t missedReadings = 0;
        uint32_t lastGoodMs = 0;
        uint32_t lastAttemptMs = 0;
        bool hasReading = false;
        uint8_t level = 0;
        uint8_t lowerCandidate = 0;
        uint8_t lowerCount = 0;

        bool fresh(uint32_t now) const
        {
            return hasReading && uint32_t(now - lastGoodMs) <= STALE_AFTER_MS;
        }

        uint8_t effectiveLevel(uint32_t now) const
        {
            return fresh(now) || level == MAX_WARNING_LEVEL ? level : 0;
        }

        void update(uint32_t durationUs, uint32_t now)
        {
            if (uint32_t(now - lastAttemptMs) > STALE_AFTER_MS)
                lowerCount = 0;
            lastAttemptMs = now;

            const float cm = durationUs * 0.01715f;
            if (durationUs == 0 || cm < MIN_DISTANCE_CM || cm > MAX_DISTANCE_CM)
            {
                state = durationUs == 0 ? ReadingState::NO_ECHO : ReadingState::OUT_OF_RANGE;
                if (missedReadings < UINT16_MAX)
                    ++missedReadings;
                lowerCount = 0;
                return;
            }

            distanceCm = static_cast<uint16_t>(cm + 0.5f);
            state = ReadingState::VALID;
            hasReading = true;
            lastGoodMs = now;
            missedReadings = 0;

            const uint8_t candidate = levelForDistance(distanceCm);
            if (candidate >= level)
            {
                level = candidate;
                lowerCount = 0;
                return;
            }

            constexpr uint16_t release[] = {0, 155, 105, 75, 55, 40};
            if (distanceCm <= release[level])
            {
                lowerCount = 0;
                return;
            }

            lowerCount = candidate == lowerCandidate ? lowerCount + 1 : 1;
            lowerCandidate = candidate;
            if (lowerCount >= 2)
            {
                level = candidate;
                lowerCount = 0;
            }
        }
    };
}
