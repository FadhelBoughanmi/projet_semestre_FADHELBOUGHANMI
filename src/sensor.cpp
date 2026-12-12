#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include "sensors.h"

// ---------- Pins (change here if your Wokwi diagram differs) ----------
static const uint8_t PIN_DS18B20 = 17;
static const uint8_t PIN_DHT     = 7;
static const uint8_t PIN_DOOR    = 18;   // switch between GPIO and GND
static const uint8_t PIN_LDR     = 16;   // analog input (ADC1)
static const uint8_t PIN_MQ2_DOUT = 4;   // digital threshold output, active LOW

// ---------- Settings ----------
static const int      DOOR_OPEN_LEVEL   = LOW;   // LOW = door open (switch closed to GND)
static const bool     LDR_INVERTED      = true;  // Wokwi LDR module: AO is high when dark. Set false if reversed
static const uint32_t DS_PERIOD_MS      = 1000;  // time between two temperature requests
static const uint32_t DS_CONVERSION_MS  = 800;   // DS18B20 12-bit conversion time (~750 ms)
static const uint32_t DHT_PERIOD_MS     = 2000;  // DHT22 needs >= 2 s between reads

static OneWire           oneWire(PIN_DS18B20);
static DallasTemperature ds(&oneWire);
static DHT               dht(PIN_DHT, DHT22);

static bool     converting    = false;
static uint32_t lastDsRequest = 0;
static uint32_t lastDhtRead   = 0;
static bool     doorButtonLastReading = HIGH;
static bool     doorButtonStableState = HIGH;
static uint32_t doorDebounceStarted = 0;
static bool     simulatedDoorOpen = false;
static const uint32_t DOOR_DEBOUNCE_MS = 50;

void sensorsInit(SensorData &data) {
  pinMode(PIN_DOOR, INPUT_PULLUP);
  pinMode(PIN_LDR, INPUT);
  pinMode(PIN_MQ2_DOUT, INPUT);
  doorButtonLastReading = digitalRead(PIN_DOOR);
  doorButtonStableState = doorButtonLastReading;
  doorDebounceStarted = millis();
  simulatedDoorOpen = false;

  ds.begin();
  dht.begin();

  // One blocking read at startup only, so the controller starts with a valid value
  ds.setWaitForConversion(true);
  ds.requestTemperatures();
  float t = ds.getTempCByIndex(0);
  ds.setWaitForConversion(false);   // from now on: non-blocking

  data.storageValid = (t != DEVICE_DISCONNECTED_C);
  data.storageTemp  = data.storageValid ? t : NAN;
  data.ambientTemp  = NAN;
  data.ambientHum   = NAN;
  data.doorOpen     = false;
  data.lightLevel   = 0;
  data.gasDetected  = false;

  lastDsRequest = millis();
  lastDhtRead   = millis() - DHT_PERIOD_MS;   // read DHT22 on first loop
}

void sensorsUpdate(SensorData &data) {
  uint32_t now = millis();

  // --- DS18B20: request, then read later (no delay) ---
  if (!converting) {
    if (now - lastDsRequest >= DS_PERIOD_MS) {
      ds.requestTemperatures();
      lastDsRequest = now;
      converting = true;
    }
  } else if (now - lastDsRequest >= DS_CONVERSION_MS) {
    float t = ds.getTempCByIndex(0);
    data.storageValid = (t != DEVICE_DISCONNECTED_C);
    if (data.storageValid) data.storageTemp = t;
    converting = false;
  }

  // --- DHT22 ---
  if (now - lastDhtRead >= DHT_PERIOD_MS) {
    lastDhtRead = now;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h)) data.ambientHum  = h;
    if (!isnan(t)) data.ambientTemp = t;
  }

  // --- Door button: each debounced press toggles the simulated door state ---
  bool buttonReading = digitalRead(PIN_DOOR);
  if (buttonReading != doorButtonLastReading) {
    doorButtonLastReading = buttonReading;
    doorDebounceStarted = now;
  }
  if (now - doorDebounceStarted >= DOOR_DEBOUNCE_MS &&
      buttonReading != doorButtonStableState) {
    doorButtonStableState = buttonReading;
    if (doorButtonStableState == DOOR_OPEN_LEVEL) {
      simulatedDoorOpen = !simulatedDoorOpen;
    }
  }
  data.doorOpen = simulatedDoorOpen;

  // --- MQ-2: digital threshold output is LOW when gas exceeds its setpoint ---
  data.gasDetected = (digitalRead(PIN_MQ2_DOUT) == LOW);

  // --- Light (third sensor) ---
  // Utility: detects light inside the cold room (door opened or lamp left on),
  // which confirms the door state and helps spot wasted energy.
  int raw = analogRead(PIN_LDR);               // 0..4095
  int pct = map(raw, 0, 4095, 0, 100);
  data.lightLevel = LDR_INVERTED ? (100 - pct) : pct;
}