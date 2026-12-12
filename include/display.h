#pragma once
#include "sensors.h"
#include "controller.h"

void displayInit();
void displayUpdate(const SensorData &s, const ControllerOutput &c);