#pragma once

// Serveur HTTP (port 80) : page telecommande virtuelle, API REST, WebSocket /ws, mise a jour firmware.
// Demarre par wifi_manager une fois le reseau pret.
void web_server_begin();
void web_server_update(); // diffusion periodique de l'etat aux clients WebSocket
