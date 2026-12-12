#include <Arduino.h>
#include "sensors.h"
#include "controller.h"
#include "alarm.h"
#include "display.h"

static SensorData       sensors;
static ControllerOutput control;

void setup() {
  Serial.begin(115200);
  sensorsInit(sensors);
  controllerInit(control);
  alarmInit();
  displayInit();
}

void loop() {
  sensorsUpdate(sensors);                 // 1. read inputs
  controllerUpdate(sensors, control);     // 2. decide
  alarmUpdate(control);                   // 3. LEDs + buzzer
  displayUpdate(sensors, control);        // 4. screen

  // Serial log once per second (no delay)
  static uint32_t lastLog = 0;
  if (millis() - lastLog >= 1000) {
    lastLog = millis();
    Serial.printf("Stock=%.1fC Amb=%.1fC Hum=%.0f%% Door=%s(%us) Light=%d%% Gas=%s Comp=%s State=%s Cause=%s\n",
                  sensors.storageTemp, sensors.ambientTemp, sensors.ambientHum,
                  sensors.doorOpen ? "OPEN" : "CLOSED", (unsigned)control.doorOpenSeconds,
                  sensors.lightLevel, sensors.gasDetected ? "ALERT" : "OK",
                  control.compressorOn ? "ON" : "OFF",
                  controllerStateText(control.state), controllerCauseText(control.cause));
  }
}