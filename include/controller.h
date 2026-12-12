#pragma once
#include <Arduino.h>
#include "sensors.h"

enum SystemState { STATE_NORMAL, STATE_COOLING, STATE_ALARM };
enum AlarmCause  {
  CAUSE_NONE,
  CAUSE_TEMP_HIGH,
  CAUSE_DOOR_OPEN,
  CAUSE_SENSOR_FAULT,
  CAUSE_GAS_DETECTED
};

struct ControllerOutput {
  SystemState state;
  AlarmCause  cause;
  bool        compressorOn;     // simulated cooling (LED only)
  bool        alarmActive;
  uint32_t    doorOpenSeconds;  // time the door has been open
};

void controllerInit(ControllerOutput &out);
void controllerUpdate(const SensorData &in, ControllerOutput &out);
void controllerUpdateAt(const SensorData &in, ControllerOutput &out, uint32_t now);

const char *controllerStateText(SystemState s);
const char *controllerCauseText(AlarmCause c);