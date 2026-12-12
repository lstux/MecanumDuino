// Liaison ESP-NOW vers MecanumDuino : envoi des voies à 100 Hz, réception de la télémétrie.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "espnow_proto.h"

typedef struct {
    bool     linked;                  // adresse MAC du robot apprise (envoi en unicast)
    uint8_t  peer[6];
    uint32_t sent;                    // paquets RC envoyés
    uint32_t send_fail;               // échecs d'envoi (pas d'accusé en unicast, file pleine...)
    uint16_t ch[ESPNOW_NUM_CHANNELS]; // dernières voies envoyées
    uint8_t  rc_flags;                // ESPNOW_RC_*

    bool     tlm_valid;               // au moins une télémétrie reçue
    uint32_t tlm_age_ms;              // âge de la dernière télémétrie
    uint16_t vbat_mv;
    uint8_t  vbat_pct;
    uint8_t  robot_flags;             // ESPNOW_TLM_*
    uint8_t  lq;                      // qualité du lien vue par le robot (%)
    int8_t   rssi;                    // RSSI de la dernière télémétrie (dBm)
} espnow_status_t;

// Initialise NVS, Wi-Fi (STA sans connexion, canal fixe) et ESP-NOW, puis lance la tâche d'envoi.
void espnow_link_start(void);

// Copie l'état courant (thread-safe).
void espnow_link_get(espnow_status_t *out);
