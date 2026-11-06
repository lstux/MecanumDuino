#pragma once
#include <Arduino.h>
#include "config.h"
#include "pins_config.h"

void mecanum_begin();
void mecanum_failsafe();
void mecanum_update(int roll, int pitch, int yaw, bool armed);
