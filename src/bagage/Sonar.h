#ifndef SONAR_H
#define SONAR_H

class Sonar
{
public:
    Sonar(int trigger_pin, int echo_pin);
    float MakeMeasurement();
    void begin();

private:
    int trigger_pin;
    int echo_pin;
};

#endif 