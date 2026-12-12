#pragma once
#include "controller.h"

void alarmInit();
void alarmUpdate(const ControllerOutput &ctrl);   // LEDs + buzzer, non-blocking