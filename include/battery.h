#pragma once
#include <Arduino.h>
#include "config.h"
#include "pins_config.h"

inline float battery_voltage() {
  // analogReadMilliVolts : lecture corrigee par l'etalonnage d'usine de l'ADC (plus juste que brut x 3,3 / 4095)
  return analogReadMilliVolts(BATTERY_PIN) / 1000.0f * BATTERY_COEFFICIENT;
}
