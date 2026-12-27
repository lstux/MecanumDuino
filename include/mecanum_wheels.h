#pragma once
#include <Arduino.h>
#include "config.h"
#include "pins_config.h"

void mecanum_begin();
void mecanum_failsafe();
void mecanum_update(int roll, int pitch, int yaw, bool armed); // voies RC en us
// Consignes normalisees -1..1, meme convention que les sticks (droite / avant / droite = positif)
void mecanum_drive(float roll, float pitch, float yaw, bool armed);

// Acces direct pour le mode test
void mecanum_motor(uint8_t n, int speed); // n = 1..4, speed = -255..255 (sens du moteur deja corrige)
void mecanum_counts(long counts[4]);  // compteurs, signe de l'encodeur deja corrige
void mecanum_reset_counts();

// Sens des moteurs et des encodeurs (bit 0 = M1 ... bit 3 = M4 ; 1 = inverse), gardes en NVS
uint8_t mecanum_motor_inverted();
uint8_t mecanum_encoder_inverted();
void mecanum_set_inverted(uint8_t motors, uint8_t encoders);  // applique et enregistre

// Essai d'une roue (app tablette) : tourne MOTOR_TEST_MS a MOTOR_TEST_SPEED dans le sens dir (+1/-1).
// mecanum_test_running() arrete la roue a la fin du delai ; mecanum_failsafe() l'annule.
void mecanum_test_start(uint8_t n, int dir);
bool mecanum_test_running();
