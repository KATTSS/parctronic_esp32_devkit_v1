#include <Arduino.h>
#include "Sonar.h"

Sonar::Sonar(int trigger_pin, int echo_pin)
{
    this->trigger_pin = trigger_pin;
    this->echo_pin = echo_pin;
};

float Sonar::MakeMeasurement()
{
    digitalWrite(this->trigger_pin, LOW);
    delayMicroseconds(5);
    digitalWrite(this->trigger_pin, HIGH);
    delayMicroseconds(100);
    digitalWrite(this->trigger_pin, LOW);

    float duration = pulseIn(this->echo_pin, HIGH, 30000);
    return duration > 0 ? duration : -1;
}

void Sonar::begin()
{
    pinMode(trigger_pin, OUTPUT);
    pinMode(echo_pin, INPUT);
};
