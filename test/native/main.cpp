#include <cassert>
#include <cmath>
#include <cstdio>
#include <Packets.h>
#include "../../src/bagage/Sonar.h"
#include "../../src/salon/Buzzer.h"

using namespace Parktronic;

static uint32_t tone = 0;
static unsigned attachCalls = 0;
static bool attachOk = true;
static int echo = LOW;
static unsigned pulseCalls = 0;
static unsigned long pulse = 0;

void digitalWrite(int, int) {}
int digitalRead(int) { return echo; }
void pinMode(int, int) {}
void delayMicroseconds(unsigned int) {}
unsigned long pulseIn(int, int, unsigned long timeout)
{
    assert(timeout == ECHO_TIMEOUT_US);
    ++pulseCalls;
    return pulse;
}
bool ledcAttach(uint8_t, uint32_t, uint8_t)
{
    ++attachCalls;
    return attachOk;
}
uint32_t ledcWriteTone(uint8_t, uint32_t frequency) { return tone = frequency; }

static uint32_t echoFor(float cm) { return std::lround(cm / 0.01715f); }

static void measurements()
{
    SensorState near, other;
    assert(!near.fresh(0));
    near.update(echoFor(30), 0);
    assert(near.level == 5 && near.fresh(0));
    other.update(0, 10);
    assert(!other.hasReading && other.distanceCm == 0 && other.level == 0);
    near.update(0, 600);
    assert(near.level == 5 && near.distanceCm == 30);
    assert(near.effectiveLevel(5000) == 5);
    near.update(echoFor(40), 5100);
    assert(near.level == 5);
    near.update(echoFor(45), 5700);
    near.update(0, 6300);
    near.update(echoFor(45), 6900);
    assert(near.level == 5);
    near.update(echoFor(45), 7500);
    assert(near.level == 4);
    near.update(echoFor(10), 8100);
    assert(near.state == ReadingState::OUT_OF_RANGE && near.distanceCm == 45);
    near.update(echoFor(401), 8700);
    assert(near.state == ReadingState::OUT_OF_RANGE);
    assert(near.effectiveLevel(10000) == 0);

    near.update(echoFor(100), 10100);
    near.update(echoFor(100), 12000);
    assert(near.level == 4);
    near.update(echoFor(100), 12600);
    assert(near.level == 2);
    near.missedReadings = UINT16_MAX;
    near.update(0, 13200);
    assert(near.missedReadings == UINT16_MAX);

    SensorState wrapped;
    wrapped.update(echoFor(100), UINT32_MAX - 200);
    assert(wrapped.fresh(100));
    assert(!wrapped.fresh(2000));
    assert(levelForDistance(35) == 5 && levelForDistance(36) == 4);
    assert(levelForDistance(150) == 1 && levelForDistance(151) == 0);
}

static void packets()
{
    DistanceDataPacket p;
    assert(sizeof(p) == 48 && validPacket(p));
    p.version = 1;
    assert(!validPacket(p));
    p.version = PACKET_VERSION;
    p.sensors[0].state = ReadingState::VALID;
    assert(!validPacket(p));
    p.sensors[0].distanceCm = 30;
    p.sensors[0].warningLevel = 5;
    assert(!validPacket(p));
    p.warningLevel = 5;
    assert(validPacket(p));
    p.sensors[0].warningLevel = p.warningLevel = 4;
    assert(!validPacket(p));
    p.sensors[0].ageMs = 0;
    assert(validPacket(p));
    p.sensors[0].state = static_cast<ReadingState>(255);
    assert(!validPacket(p));

    DistanceAckPacket ack;
    ack.session = 123;
    assert(validPacket(ack, 123) && !validPacket(ack, 124));
    ack.version = 1;
    assert(!validPacket(ack, 123));
    ack.version = PACKET_VERSION;
    ack.packet.type = PacketType::DISTANCE_DATA;
    assert(!validPacket(ack, 123));
    assert(isNewerSequence(0, UINT32_MAX));
    assert(!isNewerSequence(10, 10) && !isNewerSequence(9, 10));
}

static void sounds()
{
    AlarmBuzzer buzzer(25);
    assert(attachCalls == 0);
    assert(buzzer.begin() && tone == 0);
    buzzer.setLevel(1, false, 0);
    buzzer.update(0);
    assert(tone == 2200);
    buzzer.update(70);
    assert(tone == 0);
    buzzer.setLevel(1, false, 100);
    buzzer.update(100);
    assert(tone == 0);
    buzzer.update(800);
    assert(tone == 2200);
    buzzer.setLevel(4, false, 900);
    buzzer.update(900);
    assert(tone == 2200);
    buzzer.update(970);
    assert(tone == 0);
    buzzer.setLevel(5, true, 1000);
    buzzer.update(4000);
    assert(tone == 2200);
    buzzer.setLevel(0, true, 5000);
    buzzer.update(5000);
    assert(tone == 2200);
    buzzer.update(5070);
    assert(tone == 0);
    buzzer.update(5200);
    assert(tone == 2200);
    buzzer.update(5270);
    assert(tone == 0);
    buzzer.setLevel(1, false, UINT32_MAX - 50);
    buzzer.update(30);
    assert(tone == 0);
    buzzer.setLevel(0, false, 100);
    buzzer.update(100);
    assert(tone == 0);

    buzzer.playStartupTone(200);
    buzzer.update(200);
    assert(tone == 2800);
    buzzer.update(299);
    assert(tone == 2800);
    buzzer.update(300);
    assert(tone == 0);

    buzzer.playStartupTone(400);
    buzzer.update(400);
    assert(tone == 2800);
    buzzer.setLevel(5, false, 410);
    buzzer.update(410);
    assert(tone == 2200);
    buzzer.playStartupTone(420);
    buzzer.update(420);
    assert(tone == 2200);
    buzzer.setLevel(0, false, 430);
    buzzer.update(430);
    assert(tone == 0);

    attachOk = false;
    AlarmBuzzer unavailable(25);
    assert(!unavailable.begin());
    unavailable.setLevel(5, false, 0);
    unavailable.update(0);
    assert(tone == 0);
}

static void lostCloseTargetReminder()
{
    DistanceDataPacket packet;
    packet.warningLevel = MAX_WARNING_LEVEL;
    packet.sensors[0] = {35, 14499, ReadingState::NO_ECHO, MAX_WARNING_LEVEL};
    packet.flags = INCOMPLETE_COVERAGE | CLOSE_TARGET_LOST;
    assert(validPacket(packet) && !shouldRemindOfLostCloseTarget(packet));
    packet.sensors[0].ageMs = 14500;
    assert(shouldRemindOfLostCloseTarget(packet));
    packet.sensors[1] = {25, 0, ReadingState::VALID, MAX_WARNING_LEVEL};
    assert(!shouldRemindOfLostCloseTarget(packet));
    packet.sensors[1] = {25, 14500, ReadingState::NO_ECHO, MAX_WARNING_LEVEL};
    assert(shouldRemindOfLostCloseTarget(packet));
    packet.sensors[0].ageMs = UINT16_MAX;
    assert(shouldRemindOfLostCloseTarget(packet));

    attachOk = true;
    AlarmBuzzer buzzer(25);
    assert(buzzer.begin());
    buzzer.setLevel(MAX_WARNING_LEVEL, false, 0);
    buzzer.update(14499);
    assert(tone == 2200);

    buzzer.setLevel(MAX_WARNING_LEVEL, false, 14500, true);
    constexpr uint32_t pulseOffsets[] = {0, 200, 400, 2000};
    for (uint32_t offset : pulseOffsets)
    {
        buzzer.setLevel(MAX_WARNING_LEVEL, false, 14500 + offset, true);
        buzzer.update(14500 + offset);
        assert(tone == 2200);
        buzzer.update(14570 + offset);
        assert(tone == 0);
    }

    buzzer.setLevel(MAX_WARNING_LEVEL, false, 16600);
    buzzer.update(16600);
    buzzer.update(17500);
    assert(tone == 2200);

    buzzer.setLevel(MAX_WARNING_LEVEL, true, 18000, true);
    buzzer.update(19000);
    assert(tone == 2200);

    buzzer.setLevel(0, false, 19500);
    buzzer.update(19500);
    assert(tone == 0);
}

static void normalOperationTone()
{
    attachOk = true;
    AlarmBuzzer buzzer(25);
    assert(buzzer.begin());

    const auto tick = [&buzzer](uint32_t now, uint8_t level = 0, bool linkLost = false,
                               bool coverageReady = true, bool startup = false)
    {
        buzzer.setLevel(level, linkLost, now);
        buzzer.setNormalOperation(coverageReady && !linkLost && level == 0, now);
        if (startup)
            buzzer.playStartupTone(now);
        buzzer.update(now);
        return tone;
    };

    assert(tick(100, 0, false, true, true) == 2800);
    assert(tick(200) == 0);
    assert(tick(1100) == 0);

    assert(tick(2000, 1) == 2200);
    assert(tick(2100) == 0);
    assert(tick(3099) == 0);
    assert(tick(3100) == 3200);
    assert(tick(3179) == 3200);
    assert(tick(3180) == 0);
    assert(tick(5000) == 0);

    assert(tick(5100, 0, false, false) == 0);
    assert(tick(6200, 0, false, false) == 0);
    assert(tick(6500) == 0);
    assert(tick(7500) == 3200);
    assert(tick(7510, 0, false, false) == 0);

    assert(tick(8000, 0, true) == 2200);
    assert(tick(10010, 0, true) == 0);
    assert(tick(10100) == 0);
    assert(tick(11099) == 0);
    assert(tick(11100) == 3200);
    assert(tick(11105, 5) == 2200);
}

static void sonar()
{
    Sonar sonar(14, 27);
    sonar.begin();
    echo = HIGH;
    assert(sonar.MakeMeasurement() == 0 && pulseCalls == 0);
    echo = LOW;
    pulse = 1500;
    assert(sonar.MakeMeasurement() == 1500 && pulseCalls == 1);
    pulse = 0;
    assert(sonar.MakeMeasurement() == 0);
}

int main()
{
    measurements();
    packets();
    sounds();
    lostCloseTargetReminder();
    normalOperationTone();
    sonar();
    std::puts("Measurement, packet, buzzer and sonar checks passed");
}
