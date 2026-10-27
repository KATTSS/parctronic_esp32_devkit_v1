#include <Arduino.h>
#include <EspNowManager.h>
#include <Packets.h>
#include "Buzzer.h"
#include <atomic>

static const char *TAG = "MAIN";

EspNowManager net;
static Buzzer buzzer(25, false);

static std::atomic<float> g_distance{0.0f};
static std::atomic<bool> g_new_data{false};

void setup()
{
    Logger::begin();
    LOG_I(TAG, "=== START ===");
    LOG_I(TAG, "DistanceDataPacket size = %zu", sizeof(DistanceDataPacket));

    buzzer.Initialize();
    net.begin();

    net.onPacket<DistanceDataPacket>(
        PacketType::DISTANCE_DATA,
        [](const esp_now_recv_info_t *info, const DistanceDataPacket &packet)
        {
            Serial.printf("Got packet! Distance: %.2f\n", packet.distance_cm);
            g_distance.store(packet.distance_cm, std::memory_order_relaxed);
            g_new_data.store(true, std::memory_order_release);
        });
}

void loop()
{
    if (g_new_data.load(std::memory_order_acquire))
    {
        g_new_data.store(false, std::memory_order_relaxed);
        float d = g_distance.load(std::memory_order_relaxed);
        buzzer.DistanceBuzz(d);
    }
    delay(10);
}