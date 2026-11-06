#pragma once
#include <Arduino.h>
#include <AlfredoCRSF.h>

// Arbitrage des sources de commande : la radio ELRS est toujours prioritaire,
// le web ne commande que si le lien radio est absent.
enum ControlSource { CONTROL_NONE, CONTROL_ELRS, CONTROL_WEB };

// A appeler a chaque tour de loop (hors mode test) : applique la commande de la source active.
void control_update(AlfredoCRSF &crsf);

ControlSource control_source();
const char *control_source_name();
bool control_armed();

// Commandes web : appelables depuis la tache du serveur web.
// Retournent false si refusees (lien radio actif, ou non arme pour drive).
bool control_web_arm(bool on);
bool control_web_drive(float roll, float pitch, float yaw); // -1..1, convention des sticks
bool control_web_servo(uint8_t ch, int us);                 // us <= 0 : coupe l'impulsion
void control_web_disarm();

// Arret force (mise a jour firmware en cours, etc.)
void control_lock(bool locked);
