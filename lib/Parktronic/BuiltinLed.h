#pragma once

#include <Arduino.h>

namespace Parktronic
{
    inline void setupBuiltinLED()
    {
        pinMode(LED_BUILTIN, OUTPUT);
        digitalWrite(LED_BUILTIN, LOW);
    }

    inline bool statusFlashes(uint32_t now, uint8_t count)
    {
        constexpr uint32_t FLASH_MS = 150;
        constexpr uint32_t SLOT_MS = 2 * FLASH_MS;
        const uint32_t phase = now % 1500;
        return phase / SLOT_MS < count && phase % SLOT_MS < FLASH_MS;
    }
}
