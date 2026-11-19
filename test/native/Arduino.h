#pragma once
#include <stdint.h>

constexpr int LOW = 0;
constexpr int HIGH = 1;
constexpr int OUTPUT = 1;
constexpr int INPUT = 0;

void digitalWrite(int pin, int value);
int digitalRead(int pin);
void pinMode(int pin, int mode);
void delayMicroseconds(unsigned int us);
unsigned long pulseIn(int pin, int state, unsigned long timeout);
bool ledcAttach(uint8_t pin, uint32_t frequency, uint8_t resolution);
uint32_t ledcWriteTone(uint8_t pin, uint32_t frequency);
