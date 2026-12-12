// Configuration par Bluetooth LE (page « Config BLE » du site, Web Bluetooth).
//
// Le BLE partage la radio avec ESP-NOW : il n'est proposé que télécommande désarmée,
//   - au bout de BLE_IDLE_MS désarmée,
//   - ou tout de suite sur un appui long (BLE_LONGPRESS_MS) sur BOOT ou sur OK.
// À l'armement, la connexion est coupée et l'annonce arrêtée.
//
// Service GATT (UUID 8d1f000X-6a3e-4c2b-9f4e-6d6563615243) :
//   0001 service
//   0002 infos   (lecture)            : JSON {"board","fw","joy","vid","pid"}
//   0003 état    (lecture, notif. 10 Hz) : voir ble_status_t dans ble_config.c
//   0004 config  (lecture, écriture)  : table des voies + calibration ADS1115, appliquée aussitôt
//   0005 commande (écriture, 1 octet) : 1 = enregistrer en NVS, 2 = valeurs par défaut, 3 = relire la NVS
#pragma once
#include <stdint.h>

#define BLE_IDLE_MS       60000
#define BLE_LONGPRESS_MS  2000

typedef enum {
    BLE_STATE_OFF,          // télécommande armée, ou délai pas encore écoulé
    BLE_STATE_ADVERTISING,  // visible depuis la page de configuration
    BLE_STATE_CONNECTED,
} ble_state_t;

// À appeler après espnow_link_start() (NVS et Wi-Fi initialisés).
void ble_config_start(void);
ble_state_t ble_config_state(void);
