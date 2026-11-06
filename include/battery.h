#pragma once
#include <Arduino.h>
#include "config.h"
#include "pins_config.h"

inline float battery_voltage() {
  return ((float)analogRead(BATTERY_PIN) / 4095.0) * 3.3 * BATTERY_COEFFICIENT;
}
