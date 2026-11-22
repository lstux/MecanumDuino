#pragma once
#include <Arduino.h>

// Reception de la telecommande DIY (dossier controller/) en ESP-NOW.
// Protocole : common/espnow_proto.h (16 voies au format CRSF, telemetrie en retour).

// Allume la radio Wi-Fi (STA, sans connexion) sur ESPNOW_CHANNEL et demarre ESP-NOW.
// A appeler dans setup(), avant tout demarrage du Wi-Fi.
void espnow_begin();

// A appeler a chaque tour de loop : enregistre la telecommande comme pair,
// calcule le LQ et envoie la telemetrie.
void espnow_update(bool armed);

// Trame RC valide recue depuis moins de ESPNOW_FAILSAFE_MS (et telecommande hors failsafe)
bool espnow_link_up();

// Voie 1..16 en microsecondes (988..2012), comme AlfredoCRSF::getChannel()
int espnow_channel_us(uint8_t ch);

// % de trames recues sur la derniere seconde (100 Hz attendus)
uint8_t espnow_lq();

// Adresse MAC de la telecommande ("" si jamais vue)
String espnow_peer();
