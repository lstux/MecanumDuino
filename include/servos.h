#pragma once
#include <Arduino.h>
#include "config.h"

// Numeros de servo : 0..5 = sorties du PCA9685 (bras) ; 6/7 = camera, sur GPIO directes
// (CAM_PAN_PIN / CAM_TILT_PIN, cf. pins_config.h), disponibles meme sans PCA9685.
#define SERVO_ARM_1    0
#define SERVO_ARM_2    1
#define SERVO_ARM_3    2
#define SERVO_ARM_4    3
#define SERVO_ARM_5    4
#define SERVO_ARM_6    5
#define SERVO_CAM_PAN  6
#define SERVO_CAM_TILT 7
#define SERVO_COUNT    8

// Wire doit deja etre initialise (Wire.begin). Retourne false si le PCA9685 ne repond pas
// (les servos camera fonctionnent quand meme).
// Aucun servo n'est commande : les sorties restent sans impulsion tant qu'on n'appelle pas servo_write_us().
bool servos_begin();
bool servos_present();

// Impulsion en microsecondes, bornee par les limites du servo (cf. servo_set_limits).
void servo_write_us(uint8_t servo, uint16_t us);
// Angle 0..180, converti selon les limites du servo.
void servo_write_angle(uint8_t servo, float degrees);
void servo_set_limits(uint8_t servo, uint16_t min_us, uint16_t max_us);
// Coupe l'impulsion : le servo n'est plus maintenu.
void servo_release(uint8_t servo);
void servos_release_all();
