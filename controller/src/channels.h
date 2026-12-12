// Mixage : construit les 16 voies (format CRSF 172..1811) à partir des entrées.
//
// Chaque voie a une source (table de mapping) et une inversion éventuelle. La table et la
// calibration des manches ADS1115 se modifient en BLE (page « Config BLE » du site) et sont
// enregistrées en NVS.
//
// Mapping par défaut (AETR) :
//   1 roll, 2 pitch, 3 gaz, 4 lacet : axes USB 0..3, sinon voies 0..3 de l'ADS1115
//   5 armement : bascule sur AUX1 (refusé si gaz > 10 %)
//   6..9 : boutons 1..4 du joystick, sinon AUX2, AUX3, AUX4, OK (momentanés)
//  10, 11 : potentiomètres 1 et 2
//  12..16 : boutons 5..9 du joystick, sinon centre
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "espnow_proto.h"

typedef enum {
    CH_SRC_NONE,        // centre
    CH_SRC_STICK,       // index 0..3 : axe USB index, sinon voie ADS1115 index
    CH_SRC_JOY_AXIS,    // axe USB index uniquement
    CH_SRC_ADS,         // voie ADS1115 index uniquement
    CH_SRC_POT,         // potentiomètre index
    CH_SRC_SWITCH,      // index 0..3 : bouton joystick index, sinon AUX2/AUX3/AUX4/OK
    CH_SRC_JOY_BUTTON,  // bouton joystick index (0 = bouton 1), sinon centre
    CH_SRC_LOCAL_BUTTON,// bouton local index (button_id_t)
    CH_SRC_ARM,         // état d'armement
} ch_source_t;

typedef struct {
    uint8_t source;     // ch_source_t
    uint8_t index;
    bool    invert;
} ch_map_t;

// Calibration d'une voie ADS1115 (valeurs brutes, gain ±4,096 V)
typedef struct {
    int16_t min, center, max;
} ads_cal_t;

#define CH_N_ADS 4

// Configuration modifiable : table des voies + calibration ADS1115
typedef struct {
    ch_map_t  map[ESPNOW_NUM_CHANNELS];
    ads_cal_t ads[CH_N_ADS];
} ch_config_t;

// Lecture / remplacement de la configuration courante (thread-safe, appliquée aussitôt)
void channels_get_config(ch_config_t *out);
void channels_set_config(const ch_config_t *in);
void channels_default_config(ch_config_t *out);
// NVS : charge au démarrage (valeurs par défaut si rien d'enregistré), enregistre sur demande.
// La NVS doit être initialisée (espnow_link_start le fait).
void channels_load(void);
esp_err_t channels_save(void);

// Index des voies utilisées par la logique d'armement
#define CH_THROTTLE 2
#define CH_ARM      4

// Calcule les voies. Renvoie les drapeaux ESPNOW_RC_* (armé, failsafe).
uint8_t channels_update(uint16_t out[ESPNOW_NUM_CHANNELS]);

// Désarme (par exemple sur perte de lien).
void channels_disarm(void);
bool channels_armed(void);
