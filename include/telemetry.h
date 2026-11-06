#pragma once
#include <AlfredoCRSF.h>

// Envoie la telemetrie vers la radio ELRS (a appeler a chaque tour de loop, apres crsf.update()).
// Pour l'instant : capteur batterie (tension, % estime). Visible dans "Telemetry > Discover new" sur EdgeTX.
void telemetry_update(AlfredoCRSF &crsf);

// Tension batterie lissee et pourcentage estime (mis a jour par telemetry_update)
float telemetry_battery_voltage();
uint8_t telemetry_battery_percent();
