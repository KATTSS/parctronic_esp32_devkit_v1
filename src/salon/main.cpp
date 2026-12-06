#include <Arduino.h>
#include <BuiltinLed.h>
#include <EspNowManager.h>
#include <Packets.h>
#include <algorithm>
#include <cstdio>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Buzzer.h"
using namespace Parktronic;

EspNowManager net(WIFI_STA, WIFI_POWER_8_5dBm);
AlarmBuzzer buzzer(25);
bool buzzerReady = false;

struct ReceivedPacket
{
    DistanceDataPacket data;
    uint32_t receivedAt;
    uint8_t sender[6];
};

StaticQueue_t queueStorage;
uint8_t queueBuffer[sizeof(ReceivedPacket)];
QueueHandle_t receivedPackets = nullptr;

void acknowledgePacket(const ReceivedPacket &received)
{
    const uint32_t now = millis();
    static uint32_t lastAttemptAt = now - ACK_INTERVAL_MS;
    static bool peerReady = false;

    if (uint32_t(now - lastAttemptAt) < ACK_INTERVAL_MS)
        return;
    lastAttemptAt = now;

    const MacAddress peer(received.sender);
    if (!peerReady)
        peerReady = net.addPeer(peer);
    if (peerReady)
    {
        DistanceAckPacket ack;
        ack.session = received.data.session;
        ack.sequence = received.data.sequence;
        net.send(peer, ack);
    }
}

void updateStatusLED(uint32_t now, bool linkLost, bool fullPoll, bool incompleteCoverage, uint8_t level)
{
    bool ledOn = fullPoll;
    if (linkLost)
        ledOn = statusFlashes(now, 2);
    else if (incompleteCoverage)
        ledOn = statusFlashes(now, level == 0 ? 1 : 3);
    else if (level != 0)
        ledOn = now % 250 < 125;
    else if (!buzzerReady)
        ledOn = statusFlashes(now, 4);

    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
}

void logState(uint32_t now, const ReceivedPacket *received, bool accepted,
              uint8_t appliedLevel, bool linkLost, uint16_t buzzerHz, bool closeTargetReminder)
{
    char packetFields[48] = ",,,,";
    if (received)
    {
        const auto &packet = received->data;
        std::snprintf(packetFields, sizeof(packetFields), "%lu,%lu,%lu,%u,%u",
                      static_cast<unsigned long>(received->receivedAt),
                      static_cast<unsigned long>(packet.session), static_cast<unsigned long>(packet.sequence),
                      static_cast<unsigned>(packet.warningLevel), static_cast<unsigned>(accepted));
    }

    LOG_I("SALON_CSV", "%lu,%s,%u,%u,%u,%u", static_cast<unsigned long>(now), packetFields,
          static_cast<unsigned>(appliedLevel), static_cast<unsigned>(linkLost),
          static_cast<unsigned>(buzzerHz), static_cast<unsigned>(closeTargetReminder));
}

void setup()
{
    Logger::begin();
    setupBuiltinLED();
    buzzerReady = buzzer.begin();
    if (!buzzerReady)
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
    static bool fullPoll = false;
    static bool incompleteCoverage = false;
    static bool startupHandled = false;
    static bool remindOfLostCloseTarget = false;
    static uint8_t sender[6] = {};
    static uint32_t session = 0;
    static uint32_t sequence = 0;
    static uint32_t lastReceivedAt = millis();
    static uint8_t level = 0;
    ReceivedPacket received;
    bool startupReady = false;
    bool accepted = false;

    const bool packetDequeued = xQueueReceive(receivedPackets, &received, 0) == pdTRUE;
    if (packetDequeued)
    {
        const auto &packet = received.data;
        const bool sameSender = !hasPacket || memcmp(sender, received.sender, sizeof(sender)) == 0;
        const bool newer = !hasPacket || packet.session != session || isNewerSequence(packet.sequence, sequence);

        if (sameSender && newer)
        {
            accepted = true;
            memcpy(sender, received.sender, sizeof(sender));
            session = packet.session;
            sequence = packet.sequence;
            lastReceivedAt = received.receivedAt;
            level = packet.warningLevel;
            remindOfLostCloseTarget = shouldRemindOfLostCloseTarget(packet);
            hasPacket = true;

            fullPoll = std::all_of(packet.sensors, packet.sensors + SENSOR_COUNT,
                [](const SensorReading &reading) { return reading.state != ReadingState::NOT_MEASURED; });
            incompleteCoverage = fullPoll && (packet.flags & (INCOMPLETE_COVERAGE | CLOSE_TARGET_LOST)) != 0;
            if (!startupHandled && fullPoll)
            {
                startupHandled = true;
                startupReady = true;
            }
            acknowledgePacket(received);
        }
    }

    const uint32_t now = millis();
    const bool linkLost = uint32_t(now - lastReceivedAt) >= Parktronic::LINK_TIMEOUT_MS;
    const bool closeTargetReminder = remindOfLostCloseTarget && !linkLost;
    buzzer.setLevel(level, linkLost, now, closeTargetReminder);
    const bool normal = buzzerReady && !linkLost && fullPoll && !incompleteCoverage && level == 0;
    buzzer.setNormalOperation(normal, now);
    if (startupReady)
        buzzer.playStartupTone(now);
    const uint16_t previousBuzzerHz = buzzer.frequencyHz();
    buzzer.update(now);
    updateStatusLED(now, linkLost, fullPoll, incompleteCoverage, level);

    constexpr uint32_t LOG_INTERVAL_MS = 1000;
    static uint32_t lastLogAt = now - LOG_INTERVAL_MS;
    static bool lastLoggedLinkLost = false;
    const uint16_t buzzerHz = buzzer.frequencyHz();
    if (packetDequeued || linkLost != lastLoggedLinkLost || buzzerHz != previousBuzzerHz ||
        uint32_t(now - lastLogAt) >= LOG_INTERVAL_MS)
    {
        logState(now, packetDequeued ? &received : nullptr, accepted, level, linkLost,
                 buzzerHz, closeTargetReminder);
        lastLogAt = now;
        lastLoggedLinkLost = linkLost;
    }
    delay(5);
}
