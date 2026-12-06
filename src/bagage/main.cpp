#include <Arduino.h>
#include <BuiltinLed.h>
#include <EspNowManager.h>
#include <Packets.h>
#include <algorithm>
#include <atomic>
#include <esp_system.h>
#include "Sonar.h"

using namespace Parktronic;

Sonar sonars[SENSOR_COUNT] = {
    {14, 27}, {26, 25}, {33, 32}, {22, 23}, {19, 21}, {4, 18}};
constexpr uint8_t POLL_ORDER[SENSOR_COUNT] = {0, 3, 1, 4, 2, 5};
SensorState sensors[SENSOR_COUNT];

EspNowManager net(WIFI_STA, WIFI_POWER_8_5dBm);
MacAddress receiverMac({0xB0, 0x3F, 0xD3, 0x5A, 0xB6, 0x38});
DistanceDataPacket packet;
bool networkReady = false;
std::atomic<uint32_t> lastAckAt{0};

void sendMeasurements(uint32_t now)
{
  packet.warningLevel = 0;
  packet.flags = 0;
  ++packet.sequence;

  for (size_t i = 0; i < SENSOR_COUNT; ++i)
  {
    const auto &sensor = sensors[i];
    auto &reading = packet.sensors[i];
    const uint32_t age = now - sensor.lastGoodMs;
    reading.distanceCm = sensor.distanceCm;
    reading.ageMs = sensor.hasReading && age < UINT16_MAX ? age : UINT16_MAX;
    reading.state = sensor.state;
    reading.warningLevel = sensor.effectiveLevel(now);

    if (!sensor.fresh(now))
      packet.flags |= INCOMPLETE_COVERAGE;
    if (reading.warningLevel == MAX_WARNING_LEVEL &&
        (!sensor.fresh(now) || sensor.state != ReadingState::VALID))
      packet.flags |= CLOSE_TARGET_LOST;
    if (reading.warningLevel > packet.warningLevel)
      packet.warningLevel = reading.warningLevel;
  }

  if (networkReady)
    net.send(receiverMac, packet);
}

void setup()
{
  Logger::begin();
  setupBuiltinLED();
  for (auto &sonar : sonars)
    sonar.begin();

  packet.session = esp_random();
  lastAckAt.store(millis(), std::memory_order_relaxed);
  net.onPacket<DistanceAckPacket>(PacketType::DISTANCE_ACK,
                                  [](const esp_now_recv_info_t *info, const DistanceAckPacket &ack)
                                  {
                                    static bool hasAck = false;
                                    static uint32_t lastSequence = 0;
                                    if (!info || memcmp(info->src_addr, receiverMac.bytes, sizeof(receiverMac.bytes)) != 0 ||
                                        !validPacket(ack, packet.session) || (hasAck && !isNewerSequence(ack.sequence, lastSequence)))
                                      return;

                                    lastSequence = ack.sequence;
                                    hasAck = true;
                                    lastAckAt.store(millis(), std::memory_order_relaxed);
                                  });
  networkReady = net.begin() && net.addPeer(receiverMac);
  LOG_I("MAIN", "MAC: %s; sensor interval: %lu ms", net.getMacAddress().toString().c_str(),
        static_cast<unsigned long>(SENSOR_SLOT_MS));
  if (!networkReady)
    LOG_E("MAIN", "ESP-NOW unavailable; restart after checking configuration");
}

void loop()
{
  static uint32_t lastStartMs = millis();
  static uint8_t position = 0;
  static uint8_t noEchoCounts[SENSOR_COUNT] = {};
  const uint32_t now = millis();

  if (uint32_t(now - lastStartMs) >= SENSOR_SLOT_MS)
  {
    lastStartMs = now;
    const uint8_t index = POLL_ORDER[position];
    const uint32_t duration = sonars[index].MakeMeasurement();
    const uint32_t measuredAt = millis();
    sensors[index].update(duration, measuredAt);
    auto &noEchoCount = noEchoCounts[index];
    if (duration != 0)
      noEchoCount = 0;
    else if (noEchoCount < NO_ECHO_LIMIT)
      ++noEchoCount;

    sendMeasurements(measuredAt);
    LOG_D("SONAR", "%u,%u,%u,%u", index + 1, sensors[index].distanceCm,
          static_cast<unsigned>(sensors[index].state), sensors[index].missedReadings);
    position = (position + 1) % SENSOR_COUNT;
  }

  const bool missingEcho = std::any_of(noEchoCounts, noEchoCounts + SENSOR_COUNT,
                                       [](uint8_t count)
                                       { return count >= NO_ECHO_LIMIT; });
  const uint32_t lastAck = lastAckAt.load(std::memory_order_relaxed);
  const uint32_t ledNow = millis();
  const bool linkLost = !networkReady || uint32_t(ledNow - lastAck) >= LINK_TIMEOUT_MS;
  const bool echoBlink = ledNow % (2 * LED_HALF_PERIOD_MS) < LED_HALF_PERIOD_MS;
  const bool ledOn = linkLost ? statusFlashes(ledNow, 2) : missingEcho && echoBlink;
  digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
  delay(100);
}
