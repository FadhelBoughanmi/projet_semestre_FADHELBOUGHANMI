#include "controller.h"

// ---------- Scenario thresholds (example values for the simulation) ----------
static const float    COOL_ON_C      = 5.0f;    // start cooling above this
static const float    COOL_OFF_C     = 3.0f;    // stop cooling at or below this
static const float    ALARM_ON_C     = 8.0f;    // critical temperature
static const float    ALARM_OFF_C    = 7.0f;    // hysteresis: alarm clears below this
static const uint32_t DOOR_LIMIT_MS  = 30000;   // door open too long

static bool     compressorOn = false;
static bool     tempAlarm    = false;
static bool     doorAlarm    = false;
static bool     sensorFault  = false;
static bool     doorWasOpen  = false;
static uint32_t doorOpenSince = 0;

void controllerInit(ControllerOutput &out) {
  compressorOn = false;
  tempAlarm = false;
  doorAlarm = false;
  sensorFault = false;
  doorWasOpen = false;
  doorOpenSince = 0;

  out.state = STATE_NORMAL;
  out.cause = CAUSE_NONE;
  out.compressorOn = false;
  out.alarmActive = false;
  out.doorOpenSeconds = 0;
}

void controllerUpdate(const SensorData &in, ControllerOutput &out) {
  controllerUpdateAt(in, out, millis());
}

void controllerUpdateAt(const SensorData &in, ControllerOutput &out, uint32_t now) {

  // --- Door timer (non-blocking, uses millis) ---
  if (in.doorOpen) {
    if (!doorWasOpen) {
      doorWasOpen = true;
      doorOpenSince = now;
    }
    uint32_t elapsed = now - doorOpenSince;
    out.doorOpenSeconds = elapsed / 1000;
    if (elapsed >= DOOR_LIMIT_MS) doorAlarm = true;
  } else {
    doorWasOpen = false;
    doorAlarm = false;               // clears as soon as the door is closed
    out.doorOpenSeconds = 0;
  }

  // --- Storage temperature (with hysteresis) ---
  sensorFault = !in.storageValid;
  if (in.storageValid) {
    // Critical alarm: on above 8 C, off below 7 C
    if (in.storageTemp > ALARM_ON_C)       tempAlarm = true;
    else if (in.storageTemp < ALARM_OFF_C) tempAlarm = false;

    // Simulated compressor: on above 5 C, off at or below 3 C
    if (in.storageTemp > COOL_ON_C)        compressorOn = true;
    else if (in.storageTemp <= COOL_OFF_C) compressorOn = false;
  } else {
    compressorOn = false;            // no valid measure: do not cool blindly
  }

  // --- Outputs ---
  // Explicit alarm rule: alarm stops only when temperature is back below 7 C,
  // the door is closed and the sensor works.
  out.alarmActive  = in.gasDetected || tempAlarm || doorAlarm || sensorFault;
  out.compressorOn = compressorOn;

  if (in.gasDetected)   out.cause = CAUSE_GAS_DETECTED;
  else if (tempAlarm)   out.cause = CAUSE_TEMP_HIGH;
  else if (doorAlarm)   out.cause = CAUSE_DOOR_OPEN;
  else if (sensorFault) out.cause = CAUSE_SENSOR_FAULT;
  else                  out.cause = CAUSE_NONE;

  if (out.alarmActive)       out.state = STATE_ALARM;
  else if (compressorOn)     out.state = STATE_COOLING;
  else                       out.state = STATE_NORMAL;
}

const char *controllerStateText(SystemState s) {
  switch (s) {
    case STATE_NORMAL:  return "NORMAL";
    case STATE_COOLING: return "COOLING";
    default:            return "ALARM";
  }
}

const char *controllerCauseText(AlarmCause c) {
  switch (c) {
    case CAUSE_TEMP_HIGH:    return "HIGH TEMP";
    case CAUSE_DOOR_OPEN:    return "DOOR > 30s";
    case CAUSE_SENSOR_FAULT: return "SENSOR FAULT";
    case CAUSE_GAS_DETECTED: return "GAS DETECTED";
    default:                 return "-";
  }
}