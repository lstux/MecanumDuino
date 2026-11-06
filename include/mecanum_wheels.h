#pragma once
#include <Arduino.h>
#include "config.h"
#include "pins_config.h"

void mecanum_begin();
void mecanum_failsafe();
void mecanum_update(int roll, int pitch, int yaw, bool armed);

// Acces direct pour le mode test
void mecanum_motor(uint8_t n, int speed); // n = 1..4, speed = -255..255 (sens du moteur deja corrige)
void mecanum_counts(long counts[4]);
void mecanum_reset_counts();
