#pragma once

// Console de diagnostic sur le port serie (MONITOR_BAUDRATE).
// Taper "test" pour entrer, "help" pour la liste des commandes, "exit" pour sortir.
// En mode test, la conduite par radio est desactivee et les moteurs sont arretes.
// Retourne true si le mode test est actif (la boucle normale doit alors etre sautee).
bool test_mode_update();
bool test_mode_active();
