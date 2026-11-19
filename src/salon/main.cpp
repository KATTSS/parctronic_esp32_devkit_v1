#include <Arduino.h>
#include <EspNowManager.h>
#include <Packets.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Buzzer.h"

EspNowManager net(WIFI_STA, WIFI_POWER_8_5dBm);
AlarmBuzzer buzzer(25);

struct ReceivedPacket
{
    DistanceDataPacket data;
    uint32_t receivedAt;
    uint8_t sender[6];
};

StaticQueue_t queueStorage;
uint8_t queueBuffer[sizeof(ReceivedPacket)];
QueueHandle_t receivedPackets = nullptr;

void setup()
{
    Logger::begin();
    if (!buzzer.begin())
        LOG_E("MAIN", "Buzzer initialization failed");

    receivedPackets = xQueueCreateStatic(1, sizeof(ReceivedPacket), queueBuffer, &queueStorage);
    net.onPacket<DistanceDataPacket>(PacketType::DISTANCE_DATA,
        [](const esp_now_recv_info_t *info, const DistanceDataPacket &packet)
        {
            if (!info || !validPacket(packet))
                return;
            ReceivedPacket received;
            received.data = packet;
            received.receivedAt = millis();
            memcpy(received.sender, info->src_addr, sizeof(received.sender));
            xQueueOverwrite(receivedPackets, &received);
        });

    if (!net.begin())
        LOG_E("MAIN", "ESP-NOW initialization failed");
    LOG_I("MAIN", "MAC: %s", net.getMacAddress().toString().c_str());
}

void loop()
{
    static bool hasPacket = false;
    static uint8_t sender[6] = {};
    static uint32_t session = 0;
    static uint32_t sequence = 0;
    static uint32_t lastReceivedAt = millis();
    static uint8_t level = 0;
    ReceivedPacket received;

    if (xQueueReceive(receivedPackets, &received, 0) == pdTRUE)
    {
        const auto &packet = received.data;
        const uint32_t difference = packet.sequence - sequence;
        const bool sameSender = !hasPacket || memcmp(sender, received.sender, sizeof(sender)) == 0;
        const bool newer = !hasPacket || packet.session != session ||
                           (difference != 0 && difference < 0x80000000UL);

        if (sameSender && newer)
        {
            memcpy(sender, received.sender, sizeof(sender));
            session = packet.session;
            sequence = packet.sequence;
            lastReceivedAt = received.receivedAt;
            level = packet.warningLevel;
            hasPacket = true;
        }
    }

    const uint32_t now = millis();
    const bool linkLost = uint32_t(now - lastReceivedAt) >= Parktronic::LINK_TIMEOUT_MS;
    buzzer.setLevel(level, linkLost, now);
    buzzer.update(now);
    delay(5);
}
