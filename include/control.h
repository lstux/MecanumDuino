#pragma once
#include <Arduino.h>
#include <AlfredoCRSF.h>

// Arbitrage des sources de commande, par priorite : ELRS > ESP-NOW > web.
// - La source qui pilote garde la main tant qu'elle est armee et que son lien tient :
//   une source plus prioritaire qui apparait ne la coupe pas en pleine conduite.
// - Sinon, la source vivante la plus prioritaire prend la main, desarmee : sur ELRS et
//   ESP-NOW, l'interrupteur d'armement doit repasser bas puis haut pour armer.
// - Lien perdu : moteurs arretes, desarmement.
enum ControlSource { CONTROL_NONE, CONTROL_ELRS, CONTROL_ESPNOW, CONTROL_WEB };

// A appeler a chaque tour de loop (hors mode test) : applique la commande de la source active.
void control_update(AlfredoCRSF &crsf);

ControlSource control_source();
const char *control_source_name();
bool control_armed();

// Une radio (ELRS ou ESP-NOW) a la main : le web est refuse
bool control_radio_active();

// Commandes web : appelables depuis la tache du serveur web.
// Retournent false si refusees (radio active, ou non arme pour drive).
bool control_web_arm(bool on);
bool control_web_drive(float roll, float pitch, float yaw); // -1..1, convention des sticks
bool control_web_servo(uint8_t ch, int us);                 // us <= 0 : coupe l'impulsion
void control_web_disarm();

// Arret force (mise a jour firmware en cours, etc.)
void control_lock(bool locked);
