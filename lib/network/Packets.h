#pragma once
#include <Arduino.h>
#include <string>

inline constexpr uint8_t BROADCAST_MAC[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

#pragma pack(push, 1)

enum class PacketType : uint8_t
{
    UNKNOWN = 0,
    DISTANCE_DATA
};

struct PacketHeader
{
    PacketType type;
};

// Sensor packets

struct DistanceDataPacket
{
    PacketHeader packet = {PacketType::DISTANCE_DATA};
    float distance_cm;
};

#pragma pack(pop)