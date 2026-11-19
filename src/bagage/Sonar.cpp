#include <Arduino.h>
#include "Sonar.h"
#include <Parktronic.h>

Sonar::Sonar(int trigger_pin, int echo_pin)
    : trigger_pin(trigger_pin), echo_pin(echo_pin) {}

uint32_t Sonar::MakeMeasurement()
{
    if (digitalRead(echo_pin) == HIGH)
        return 0;

    digitalWrite(this->trigger_pin, LOW);
    delayMicroseconds(5);
    digitalWrite(this->trigger_pin, HIGH);
    delayMicroseconds(100);
    digitalWrite(this->trigger_pin, LOW);

    return pulseIn(this->echo_pin, HIGH, Parktronic::ECHO_TIMEOUT_US);
}

void Sonar::begin()
{
    pinMode(trigger_pin, OUTPUT);
    digitalWrite(trigger_pin, LOW);
    pinMode(echo_pin, INPUT);
}
