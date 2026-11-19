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

    attachOk = false;
    AlarmBuzzer unavailable(25);
    assert(!unavailable.begin());
    unavailable.setLevel(5, false, 0);
    unavailable.update(0);
    assert(tone == 0);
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
    sonar();
    std::puts("Measurement, packet, buzzer and sonar checks passed");
}
