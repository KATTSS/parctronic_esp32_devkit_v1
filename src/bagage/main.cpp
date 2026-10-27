#include <Arduino.h>
#include <EspNowManager.h>
#include <Packets.h>
#include "MedianFilter.h"
#include "Sonar.h"

#define TRIGGER_PIN_1 14
#define ECHO_PIN_1 27
#define TRIGGER_PIN_2 26
#define ECHO_PIN_2 25
#define TRIGGER_PIN_3 33
#define ECHO_PIN_3 32
#define TRIGGER_PIN_4 22
#define ECHO_PIN_4 23
#define TRIGGER_PIN_5 19
#define ECHO_PIN_5 21
#define TRIGGER_PIN_6 4
#define ECHO_PIN_6 18

#define MAX_DISTANCE 400

Sonar sonar1(TRIGGER_PIN_1, ECHO_PIN_1);
Sonar sonar2(TRIGGER_PIN_2, ECHO_PIN_2);
Sonar sonar3(TRIGGER_PIN_3, ECHO_PIN_3);
Sonar sonar4(TRIGGER_PIN_4, ECHO_PIN_4);
Sonar sonar5(TRIGGER_PIN_5, ECHO_PIN_5);
Sonar sonar6(TRIGGER_PIN_6, ECHO_PIN_6);

MedianFilter filter1;
MedianFilter filter2;
MedianFilter filter3;
MedianFilter filter4;
MedianFilter filter5;
MedianFilter filter6;

int currentSensor = 1;

float duration;
int distance_cm;

int errorCount1 = 0;
int errorCount2 = 0;
int errorCount3 = 0;
int errorCount4 = 0;
int errorCount5 = 0;
int errorCount6 = 0;
const int MAX_ERRORS = 3;
DistanceDataPacket pkt;

static const char *TAG = "MAIN";

EspNowManager net;
uint8_t tempAddr[6] = {0x58, 0x2A, 0xBD, 0x60, 0x7F, 0x00};
MacAddress receiverMac(tempAddr);

void log_measurement(int sensor_id, int value_cm, int error_count);

void setup()
{
  Logger::begin();
  LOG_I(TAG, "=== START ===");

  Serial.begin(115200);
  net.begin();
  net.addPeer(receiverMac);

  sonar1.begin();
  sonar2.begin();
  sonar3.begin();
  sonar4.begin();
  sonar5.begin();
  sonar6.begin();
  // Serial.println("Парктроник инициализирован. Запуск опроса...");
  Serial.println("Sensor,Value_cm,ErrorCount,Time_ms");
}

void loop()
{
  // Опрос датчиков по очереди
  if (currentSensor == 1)
  {
    duration = sonar1.MakeMeasurement();

    if (duration == -1)
    {
      errorCount1++;
      if (errorCount1 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount1 = 0;
      }
    }
    else
    {
      errorCount1 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      // Serial.printf("Датчик 1: %d см \n", distance_cm);
      pkt.distance_cm = filter1.filter(distance_cm);
      // Serial.printf("Датчик 1 после фильтра: %f см\n", pkt.distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount1);
    currentSensor = 2;
  }
  else if (currentSensor == 2)
  {
    duration = sonar2.MakeMeasurement();

    if (duration == -1)
    {
      errorCount2++;
      if (errorCount2 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount2 = 0;
      }
    }
    else
    {
      errorCount2 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      // Serial.printf("Датчик 2: %d см \n", distance_cm);
      pkt.distance_cm = filter2.filter(distance_cm);
      // Serial.printf("Датчик 2 после фильтра: %f см\n", pkt.distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount2);
    currentSensor = 3;
  }
  else if (currentSensor == 3)
  {
    duration = sonar3.MakeMeasurement();

    if (duration == -1)
    {
      errorCount3++;
      if (errorCount3 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount3 = 0;
      }
    }
    else
    {
      errorCount3 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      // Serial.printf("Датчик 3: %d см \n", distance_cm);
      pkt.distance_cm = filter3.filter(distance_cm);
      // Serial.printf("Датчик 1 после фильтра: %f см\n", pkt.distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount3);
    currentSensor = 4;
  }
  else if (currentSensor == 4)
  {
    duration = sonar4.MakeMeasurement();

    if (duration == -1)
    {
      errorCount4++;
      if (errorCount4 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount4 = 0;
      }
    }
    else
    {
      errorCount4 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      // Serial.printf("Датчик 4: %d см \n", distance_cm);
      pkt.distance_cm = filter4.filter(distance_cm);
      // Serial.printf("Датчик 1 после фильтра: %f см\n", pkt.distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount4);
    currentSensor = 5;
  }
  else if (currentSensor == 5)
  {
    duration = sonar5.MakeMeasurement();

    if (duration == -1)
    {
      errorCount5++;
      if (errorCount5 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount5 = 0;
      }
    }
    else
    {
      errorCount5 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      // Serial.printf("Датчик 4: %d см \n", distance_cm);
      pkt.distance_cm = filter5.filter(distance_cm);
      // Serial.printf("Датчик 1 после фильтра: %f см\n", pkt.distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount4);
    currentSensor = 6;
  }
  else
  {
    duration = sonar6.MakeMeasurement();

    if (duration == -1)
    {
      errorCount6++;
      if (errorCount6 >= MAX_ERRORS)
      {
        pkt.distance_cm = -1;
        errorCount6 = 0;
      }
    }
    else
    {
      errorCount6 = 0;
      distance_cm = (duration * 0.0343) / 2.0;
      pkt.distance_cm = filter6.filter(distance_cm);
    }
    log_measurement(currentSensor, pkt.distance_cm, errorCount4);
    currentSensor = 1;
  }

  // Отправляем пакет ESP-NOW каждый цикл
  // net.send(receiverMac, pkt);

  delay(500);
}

void log_measurement(int sensor_id, int value_cm, int error_count)
{
  // Log format: Sensor,Value_cm,Error_count,Timestamp
  unsigned long now = millis();
  Serial.print(sensor_id);
  Serial.print(",");
  Serial.print(value_cm);
  Serial.print(",");
  Serial.print(error_count);
  Serial.print(",");
  Serial.println(now);
}