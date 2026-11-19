#pragma once

#include <Parktronic.h>

inline constexpr uint8_t BROADCAST_MAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
inline constexpr uint8_t PACKET_VERSION = 2;

enum class PacketType : uint8_t
{
    UNKNOWN = 0,
    DISTANCE_DATA
};

enum PacketFlags : uint8_t
{
    INCOMPLETE_COVERAGE = 1,
    CLOSE_TARGET_LOST = 2
};

#pragma pack(push, 1)
struct PacketHeader
{
    PacketType type;
};

struct SensorReading
{
    uint16_t distanceCm = 0;
    uint16_t ageMs = UINT16_MAX;
    Parktronic::ReadingState state = Parktronic::ReadingState::NOT_MEASURED;
    uint8_t warningLevel = 0;
};

struct DistanceDataPacket
{
    PacketHeader packet = {PacketType::DISTANCE_DATA};
    uint8_t version = PACKET_VERSION;
    uint32_t session = 0;
    uint32_t sequence = 0;
    SensorReading sensors[Parktronic::SENSOR_COUNT];
    uint8_t warningLevel = 0;
    uint8_t flags = 0;
};
#pragma pack(pop)

static_assert(sizeof(DistanceDataPacket) == 48, "Unexpected packet layout");

inline bool validPacket(const DistanceDataPacket &packet)
{
    using namespace Parktronic;
    if (packet.packet.type != PacketType::DISTANCE_DATA || packet.version != PACKET_VERSION ||
        packet.warningLevel > MAX_WARNING_LEVEL ||
        (packet.flags & ~(INCOMPLETE_COVERAGE | CLOSE_TARGET_LOST)))
        return false;

    uint8_t maximum = 0;
    for (const auto &reading : packet.sensors)
    {
        if (reading.state > ReadingState::OUT_OF_RANGE || reading.warningLevel > MAX_WARNING_LEVEL ||
            (reading.distanceCm != 0 &&
             (reading.distanceCm < MIN_DISTANCE_CM || reading.distanceCm > MAX_DISTANCE_CM)) ||
            (reading.state == ReadingState::VALID && reading.distanceCm == 0) ||
            (reading.warningLevel != 0 && reading.distanceCm == 0) ||
            (reading.ageMs > STALE_AFTER_MS && reading.warningLevel != 0 &&
             reading.warningLevel != MAX_WARNING_LEVEL))
            return false;
        if (reading.warningLevel > maximum)
            maximum = reading.warningLevel;
    }
    return maximum == packet.warningLevel;
}
