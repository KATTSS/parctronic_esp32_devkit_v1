#ifndef SONAR_H
#define SONAR_H

#include <stdint.h>

class Sonar
{
public:
    Sonar(int trigger_pin, int echo_pin);
    uint32_t MakeMeasurement();
    void begin();

private:
    int trigger_pin;
    int echo_pin;
};

#endif
