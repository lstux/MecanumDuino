#pragma once
#include <Arduino.h>

// Wi-Fi dans une tache dediee (ne bloque pas loop) :
// essaie les reseaux memorises (NVS), sinon point d'acces. Puis mDNS, OTA et serveur web.
void wifi_start();
bool wifi_started();

// Reseaux memorises
uint8_t wifi_count();
String wifi_ssid(uint8_t i);
bool wifi_add(const String &ssid, const String &pass); // remplace si le SSID existe deja
bool wifi_remove(uint8_t i);

// Etat courant : "off", "connecting", "sta", "ap"
const char *wifi_mode_name();
String wifi_ip();
String wifi_current_ssid();
int wifi_rssi();
