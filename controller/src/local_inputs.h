// Entrées câblées sur la télécommande : croix 5 directions, boutons auxiliaires (GPIO ou
// extension PCF8574), potentiomètres (ADC interne) et manches sur ADS1115.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"

typedef enum {
    BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_OK,
    BTN_AUX1, BTN_AUX2, BTN_AUX3, BTN_AUX4,
    BTN_COUNT
} button_id_t;

#define N_POTS     2
#define N_ADS_CH   4

typedef struct {
    uint16_t buttons;            // bit n = bouton n enfoncé (button_id_t)
    uint16_t pot[N_POTS];        // 0..4095
    bool     pot_present[N_POTS];// potentiomètre câblé (broche définie dans pins.h)
    bool     ads_present;
    bool     exp_present;        // extension d'E/S PCF8574 détectée (boutons AUX sur P0..P3)
    int16_t  ads[N_ADS_CH];      // brut ADS1115, gain ±4,096 V : 3,3 V ≈ 26400
    uint8_t  presses[BTN_COUNT]; // compteur d'appuis (déborde à 255 -> 0), pour détecter
                                 // les appuis sans consommer la file de l'interface
} local_state_t;

void local_inputs_start(i2c_master_bus_handle_t bus);
void local_inputs_get(local_state_t *out);

// Attend un appui (front descendant après anti-rebond). Renvoie false si délai écoulé.
bool local_inputs_wait_press(button_id_t *btn, TickType_t timeout);
