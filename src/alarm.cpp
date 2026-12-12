#include <Arduino.h>
#include "alarm.h"

// ---------- Pins (change here if your Wokwi diagram differs) ----------
static const uint8_t PIN_LED_NORMAL  = 39;   // yellow : normal
static const uint8_t PIN_LED_COOLING = 36;   // blue   : compressor / cooling
static const uint8_t PIN_LED_ALARM   = 2;   // red    : alarm
static const uint8_t PIN_BUZZER      = 40;

static const uint32_t BEEP_MS      = 300;
static const uint32_t BUZZER_FREQ  = 2000;

static bool buzzerState = false;

// Works with both Arduino-ESP32 core 2.x and 3.x
static void buzzerInit() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, BUZZER_FREQ, 8);
#else
  ledcSetup(0, BUZZER_FREQ, 8);
  ledcAttachPin(PIN_BUZZER, 0);
#endif
}

static void buzzerSet(bool on) {
  if (on == buzzerState) return;
  buzzerState = on;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, on ? BUZZER_FREQ : 0);
#else
  ledcWriteTone(0, on ? BUZZER_FREQ : 0);
#endif
}

void alarmInit() {
  pinMode(PIN_LED_NORMAL, OUTPUT);
  pinMode(PIN_LED_COOLING, OUTPUT);
  pinMode(PIN_LED_ALARM, OUTPUT);
  buzzerInit();
  buzzerSet(false);
}

void alarmUpdate(const ControllerOutput &ctrl) {
  static uint32_t lastToggle = 0;
  static bool phase = false;

  digitalWrite(PIN_LED_NORMAL,  ctrl.state == STATE_NORMAL);
  digitalWrite(PIN_LED_COOLING, ctrl.compressorOn);

  if (ctrl.alarmActive) {
    // Blink + beep without delay()
    if (millis() - lastToggle >= BEEP_MS) {
      lastToggle = millis();
      phase = !phase;
    }
    digitalWrite(PIN_LED_ALARM, phase);
    buzzerSet(phase);
  } else {
    phase = false;
    digitalWrite(PIN_LED_ALARM, LOW);
    buzzerSet(false);
  }
}