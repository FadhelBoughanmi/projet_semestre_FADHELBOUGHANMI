#pragma once
#include <Arduino.h>

// All sensor values in one structure, shared with the other modules
struct SensorData {
  float storageTemp;   // DS18B20, degrees C (reference measure)
  bool  storageValid;  // false if DS18B20 is disconnected
  float ambientTemp;   // DHT22, degrees C
  float ambientHum;    // DHT22, % RH
  bool  doorOpen;      // door switch
  int   lightLevel;    // LDR, 0..100 %
  bool  gasDetected;   // MQ-2 digital threshold output, active LOW
};

void sensorsInit(SensorData &data);
void sensorsUpdate(SensorData &data);   // non-blocking, call every loop()