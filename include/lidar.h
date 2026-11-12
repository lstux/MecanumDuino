#pragma once
#include <Arduino.h>

// Lidar au protocole YDLidar (X2), en reception seule sur UART0 (console sur l'USB natif)

void lidar_begin();
void lidar_update();                 // a appeler souvent : lit l'UART et decode les trames

bool lidar_ok();                     // trames recues recemment
uint16_t lidar_distance(int deg);    // mm au degre donne (0 = pas de mesure), dernier tour complet
uint16_t lidar_nearest(int center_deg, int half_width_deg, int *angle_out = nullptr);
float lidar_rps();                   // tours par seconde
uint16_t lidar_points();             // mesures valides du dernier tour
uint32_t lidar_frames();
uint32_t lidar_errors();             // erreurs de checksum
