#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "display.h"


static const uint8_t  SCREEN_W = 128;
static const uint8_t  SCREEN_H = 64;
static const uint8_t  OLED_ADDR = 0x3C;
static const uint32_t REFRESH_MS = 500;

static Adafruit_SSD1306 oled(SCREEN_W, SCREEN_H, &Wire, -1);
static bool oledOk = false;

void displayInit() {
  Wire.begin(8,9);   // SDA = GPIO8, SCL = GPIO9 (Wokwi default)
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);
  if (!oledOk) {
    Serial.println("SSD1306 not found");
    return;
  }
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println("Cold storage");
  oled.println("Starting...");
  oled.display();
}

void displayUpdate(const SensorData &s, const ControllerOutput &c) {
  static uint32_t lastRefresh = 0;
  if (!oledOk) return;
  if (millis() - lastRefresh < REFRESH_MS) return;
  lastRefresh = millis();

  oled.clearDisplay();
  oled.setCursor(0, 0);

  if (s.storageValid) oled.printf("Stock: %.1f C\n", s.storageTemp);
  else                oled.println("Stock: ERR");

  if (isnan(s.ambientTemp)) oled.println("Amb: --");
  else                      oled.printf("Amb: %.1fC  %.0f%%\n", s.ambientTemp, s.ambientHum);

  if (s.doorOpen) oled.printf("Door: OPEN %us\n", (unsigned)c.doorOpenSeconds);
  else            oled.println("Door: CLOSED");

  oled.printf("L:%d%% G:%s\n", s.lightLevel, s.gasDetected ? "ALERT" : "OK");
  oled.printf("Comp: %s\n", c.compressorOn ? "ON" : "OFF");
  oled.printf("State: %s\n", controllerStateText(c.state));

  if (c.alarmActive) {
    if (c.cause == CAUSE_GAS_DETECTED) oled.println("Cause: GAS");
    else                               oled.printf("Cause: %s\n", controllerCauseText(c.cause));
  }

  oled.display();
}