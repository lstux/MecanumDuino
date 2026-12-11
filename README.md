# MecanumDuino

Robot sur châssis à roues mecanum, piloté comme un drone FPV :

- **Contrôleur** : ESP32-S3 N16R8 (PlatformIO, framework Arduino-ESP32 3.x ou plus récent)
- **Radio** : récepteur ExpressLRS (protocole CRSF, UART1)
- **Vidéo** : VTX Walksnail Avatar Ascent Lite → lunettes Walksnail (UART2 pour l'OSD/MSP)
- **Propulsion** : 4 moteurs DC à encodeurs, un pont en H par moteur
- **À venir** : bras robot 6DOF sur PCA9685 (I2C), pan/tilt caméra sur GPIO, lidar série (protocole YDLidar, cf. docs)

Voir [docs/hardware.md](docs/hardware.md) pour le brochage et les points connus.

**Site du projet et flash en ligne** : https://lstux.github.io/MecanumDuino/ — le firmware
compilé depuis `main` s'installe depuis Chrome ou Edge, sans outil à installer
(voir [docs/installer.md](docs/installer.md)).

## Compilation

```sh
pio run              # compile
pio run -t upload    # flashe
pio device monitor   # console série (prise « USB » de la carte = USB natif)
```

## Mode test

Dans le moniteur série, taper `test` : la conduite radio est désactivée et une console
de diagnostic s'ouvre (`help` pour la liste). Elle couvre batterie, scan I2C, encodeurs,
chaque moteur, le mixage mecanum (`drive`), les voies radio, les servos et les LEDs.
`exit` pour revenir en mode normal.

## Interface web

Si la radio ELRS n'est pas connectée 5 s après le démarrage, le Wi-Fi s'active :
connexion au meilleur réseau mémorisé (5 max), sinon point d'accès
`MecanumDuino-XXXX` (mot de passe `mecanumduino`). Page sur http://mecanum.local
(ou http://192.168.4.1 en point d'accès) : télécommande virtuelle, réseaux Wi-Fi,
mise à jour du firmware.

- La radio reste prioritaire : dès qu'elle est connectée, le web passe en lecture seule.
- Sans commande web pendant 300 ms, les moteurs s'arrêtent ; après 2 s, le robot est désarmé.
- Mise à jour sans fil : depuis la page, ou `pio run -t upload --upload-port mecanum.local`
  (avec `upload_protocol = espota`).

API (paramètres en formulaire ou en query string) :

| Méthode | Route | Paramètres |
|---------|-------|-----------|
| GET  | `/api/status` | |
| GET  | `/api/lidar` | 360 distances en mm (index = degré, 0 = pas de mesure) |
| POST | `/api/arm` | `on=1` / `on=0` |
| POST | `/api/drive` | `roll`, `pitch`, `yaw` de -1 à 1 (à répéter toutes les < 300 ms) |
| POST | `/api/stop` | |
| POST | `/api/servo` | `ch` (0-15), `us` (500-2500 ou `off`) |
| GET  | `/api/wifi`, `/api/wifi/scan` | |
| POST | `/api/wifi/add`, `/api/wifi/del` | `ssid`, `pass` / `i` |
| WS   | `/ws` | `{"t":"drive","roll":0,"pitch":0.5,"yaw":0}`, `{"t":"arm","on":true}`, `{"t":"servo","ch":6,"us":1500}` ; reçoit l'état toutes les 250 ms |

## Commandes (radio)

| Voie | Fonction |
|------|----------|
| 1 (roll)  | translation latérale |
| 2 (pitch) | avant / arrière |
| 4 (yaw)   | rotation |
| 5 (AUX1)  | armement (> 1700 µs) |

Sans lien radio ou désarmé, les moteurs sont arrêtés.

## Historique

La première version (2021, Arduino Nano + L298N, librairies HBridge) est conservée
dans le tag `arduino-nano-2021`.
