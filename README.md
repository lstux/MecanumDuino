# MecanumDuino

Robot sur châssis à roues mecanum, piloté comme un drone FPV :

- **Contrôleur** : ESP32-S3 N16R8 (PlatformIO, framework Arduino-ESP32 3.x ou plus récent)
- **Radio** : récepteur ExpressLRS (protocole CRSF, UART1), ou la télécommande DIY de `controller/` en ESP-NOW
- **Vidéo** : VTX Walksnail Avatar Ascent Lite → lunettes Walksnail (UART2 pour l'OSD/MSP)
- **Propulsion** : 4 moteurs DC à encodeurs, un pont en H par moteur
- **À venir** : bras robot 6DOF sur PCA9685 (I2C), pan/tilt caméra sur GPIO, lidar série (protocole YDLidar, cf. docs)

Voir [docs/hardware.md](docs/hardware.md) pour le brochage et les points connus.

Le dossier [`controller/`](controller/README.md) contient une télécommande DIY (projet
PlatformIO séparé, ESP32-S3 + joystick USB), prévue pour piloter le robot en ESP-NOW ou via un module ELRS.

**Interface tablette** : le robot sert une application de pilotage (PWA) sur http://mecanum.local,
à installer sur une tablette Android ; [démo en ligne](https://lstux.github.io/MecanumDuino/app/).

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

## Sources de commande

Par priorité : **ELRS**, puis **ESP-NOW** (télécommande de `controller/`), puis **web**.

- La source qui pilote garde la main tant qu'elle est armée et que son lien tient : une
  source plus prioritaire qui apparaît ne la coupe pas en pleine conduite.
- Sinon, la source vivante la plus prioritaire prend la main, **désarmée** : l'interrupteur
  d'armement (voie 5) doit repasser bas puis haut. C'est aussi vrai au démarrage.
- Lien perdu (ELRS, ou 200 ms sans trame ESP-NOW) : moteurs arrêtés, désarmement.
- ESP-NOW transporte les mêmes 16 voies que CRSF : mêmes numéros de voie (`config.h`).
  Le robot renvoie à la télécommande tension batterie, état armé et LQ.
- ESP-NOW est actif dès le démarrage, sur le canal `ESPNOW_CHANNEL` (1), aussi utilisé par
  le point d'accès. Si le robot se connecte à une box, il passe sur le canal de la box :
  la télécommande devra être sur le même canal.

## Interface web

Si la radio ELRS n'est pas connectée 5 s après le démarrage, le Wi-Fi s'active :
connexion au meilleur réseau mémorisé (5 max), sinon point d'accès
`MecanumDuino-XXXX` (mot de passe `mecanumduino`). Page sur http://mecanum.local
(ou http://192.168.4.1 en point d'accès) : interface tablette (radar lidar, jauges, deux
joysticks, bras et caméra, Wi-Fi, mises à jour, thèmes Néon / Steampunk / Sombre), installable
comme application (voir [docs/installer.md](docs/installer.md)). Ancienne page sur `/classic`.
Après une modification de `data/` : `pio run -t uploadfs`.

- Une radio (ELRS ou ESP-NOW) reste prioritaire sur le web : dès qu'elle est connectée, le web passe en lecture seule.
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
