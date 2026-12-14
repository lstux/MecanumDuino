#pragma once

// Serveur HTTP (port 80) : interface tablette (LittleFS, data/), ancienne page sur /classic, API REST,
// WebSocket /ws, mise a jour du firmware ou de l'interface (/update, /update?fs=1).
// Demarre par wifi_manager une fois le reseau pret.
void web_server_begin();
void web_server_update(); // diffusion periodique de l'etat aux clients WebSocket
