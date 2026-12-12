# Télécommande multiprotocole (controller)

Radiocommande DIY sur **ESP32-S3** : un joystick USB de PC (manche d'avion, manette…)
et des commandes câblées en entrée, plusieurs sorties radio :
ESP-NOW (pour piloter MecanumDuino sans module ELRS), CRSF vers un module ELRS, nRF24L01…

Projet PlatformIO séparé du firmware du robot (`framework = espidf` : le pilote
USB hôte HID d'Espressif n'existe qu'en ESP-IDF).

## Étape 1 (ce code) : lire et afficher les entrées

- **Joystick USB** : analyse du descripteur HID au branchement, puis décodage des axes
  (X, Y, Z, Rx, Ry, Rz, Slider…), du chapeau chinois et de jusqu'à 32 boutons.
  Axes normalisés en −1000…+1000.
- **Croix 5 directions** (haut, bas, gauche, droite, OK) et 4 boutons auxiliaires, avec anti-rebond.
- **2 potentiomètres** sur l'ADC interne.
- **ADS1115** (détecté automatiquement) : 4 voies pour les manches de radio.
- **Écran OLED 1,3" SH1106** 128×64 en I2C, des pages qu'on parcourt avec GAUCHE / DROITE :
  1. radio (voir étape 2) ;
  2. joystick USB : deux repères X/Y, barres pour les axes en plus, chapeau, grille des boutons ;
  3. entrées locales : potentiomètres, ADS1115, croix, boutons auxiliaires ;
  4. infos : nom, VID:PID, nombre d'axes et de boutons, rapports/s.

Au branchement du joystick, la console série (prise « COM ») affiche son descripteur HID
en hexadécimal et la position de chaque axe. Pratique pour vérifier ce que le manche annonce.

## Étape 2 : sortie ESP-NOW

Les entrées sont mixées en **16 voies au format CRSF** (172…1811, centre 992) et envoyées
au robot en ESP-NOW à **100 Hz**. Une nouvelle page **RADIO** (la première) montre l'état
du lien, l'armement, les voies 1 à 8 et la télémétrie du robot (batterie, LQ, RSSI).

### Voies par défaut (AETR)

| Voie | Source |
|---|---|
| 1 roll | axe USB 1, sinon ADS1115 A0 |
| 2 pitch | axe USB 2 (inversé), sinon A1 |
| 3 gaz | axe USB 3 (inversé), sinon A2 ; minimum si aucune source |
| 4 lacet | axe USB 4, sinon A3 |
| 5 armement | bascule à chaque appui sur **AUX1** |
| 6 à 9 | boutons 1 à 4 du joystick, sinon AUX2, AUX3, AUX4, OK (momentanés) |
| 10, 11 | potentiomètres 1 et 2 |
| 12 à 16 | boutons 5 à 9 du joystick, sinon centre |

La table par défaut est dans `channels.c` (source, numéro, inversion). Elle se modifie, avec la
calibration des manches ADS1115, depuis la page « Config BLE » du site (voir plus bas).

**Armement** : refusé si les gaz dépassent 10 % ou s'il n'y a aucune source pour les manches
(ni joystick, ni ADS1115). Désarmement automatique si cette source disparaît, ou si le robot
ne répond plus pendant 2 s.

### Protocole

Défini dans [`common/espnow_proto.h`](../common/espnow_proto.h), en-tête C autonome à inclure tel quel
côté robot (Arduino). Petit-boutiste, structures compactées, CRC8 DVB-S2 (celui de CRSF)
sur tout le paquet sauf le dernier octet.

En-tête commun (10 octets) :

| Offset | Taille | Champ |
|---|---|---|
| 0 | 2 | magic `0x4D44` |
| 2 | 1 | version (1) |
| 3 | 1 | type : 1 = RC, 2 = télémétrie |
| 4 | 4 | bind_id = FNV-1a 32 bits de `ESPNOW_BIND_PHRASE` (« mecanumduino » → `0xD48857F6`) |
| 8 | 2 | numéro de séquence |

Paquet RC, télécommande → robot (44 octets) : en-tête, puis 16 voies `uint16` (offset 10 à 41),
drapeaux (offset 42 : bit 0 = armé, bit 1 = failsafe télécommande), CRC (offset 43).

Télémétrie, robot → télécommande (17 octets) : en-tête, puis tension en mV `uint16` (10),
pourcentage (12), RSSI réservé (13, rempli à la réception), drapeaux (14 : bit 0 = robot armé),
LQ en % de trames reçues sur la dernière seconde (15), CRC (16).

Déroulement :
- Wi-Fi en STA sans connexion, canal fixe `ESPNOW_CHANNEL` (1), le même des deux côtés.
- La télécommande émet en broadcast tant que le robot n'a pas répondu. Elle retient la MAC
  de la première télémétrie valide et passe en unicast (accusés de réception et réémissions).
  Sans télémétrie pendant 2 s, elle repasse en broadcast.
- Le robot ignore toute trame dont le bind_id ne correspond pas. Il passe en failsafe
  (moteurs coupés, désarmé) après 200 ms sans trame RC valide.

## Configuration en Bluetooth (page « Config BLE »)

La page [`docs/config/`](../docs/config/index.html) du site se connecte à la télécommande en
**Web Bluetooth** (Chrome ou Edge, sur ordinateur ou Android ; ni Firefox, ni iPhone).
Elle affiche l'état en direct (voies, joystick, boutons, ADS1115, télémétrie du robot) et permet
de changer la source de chaque voie, son inversion et la calibration des manches ADS1115.
« Appliquer » prend effet tout de suite ; « Enregistrer » le garde en NVS. Le mode démo
(`config/index.html?demo`) simule une télécommande pour essayer la page sans matériel.

Le BLE partage la radio avec ESP-NOW : la télécommande n'est visible (« MecaRC-XXXX ») que
**désarmée**, au bout d'une minute ou tout de suite après un **appui de 2 s sur BOOT ou OK**.
L'écran affiche « bt » (visible) ou « BT » (connectée). À l'armement, la connexion est coupée,
et toute écriture est refusée tant qu'elle est armée. Détail du service GATT : `src/ble_config.h`.

## Deux cartes possibles

| | ESP32-S3 DevKitC-1 N16R8 | ESP32-S3 Super Mini |
|---|---|---|
| Environnement PlatformIO | `esp32-s3-devkitc-1` | `supermini` |
| Joystick | prise USB-A câblée sur GPIO19/20 | prise USB-C de la carte + adaptateur OTG |
| Flash et console | prise « COM » | USB-C avec BOOT (joystick débranché) ; console sur IO43/IO44 |
| Boutons AUX, potentiomètres | GPIO | extension PCF8574 et ADS1115 en I2C (facultatifs) |

Le brochage de chaque carte est dans [`src/pins.h`](src/pins.h) (`BOARD_S3_DEVKITC1` ou
`BOARD_S3_SUPERMINI`, défini par l'environnement).

## Câblage (ESP32-S3 Super Mini)

Version compacte sur plaque à pastilles : le module S3 est couché, USB-C à gauche, l'écran
au-dessus (monté tête en bas, l'image est retournée par le firmware) et la croix en dessous.
Ce brochage permet de tout câbler **sans un seul croisement**.

![Plan de câblage de la télécommande S3 Super Mini](../docs/images/telecommande-supermini.png)

Plan à ouvrir dans ProtoBoardDesigner (menu → Importer) :
[`docs/telecommande-supermini.json`](../docs/telecommande-supermini.json).

| Fonction | GPIO | Remarque |
|---|---|---|
| I2C SDA / SCL | 4 / 5 | OLED (0x3C), ADS1115 (0x48) et PCF8574 (0x20) en parallèle |
| Croix : haut, bas, gauche, droite, OK | 10, 9, 12, 8, 11 | bouton entre GPIO et GND |
| Sortie CRSF vers module ELRS | 13 | connecteur 5V / GND / CRSF (étape suivante) |
| *Option* INT du PCF8574 | 2 | sinon lecture toutes les 20 ms |
| *Option* mesure batterie | 1 | pont 100k/100k depuis la pastille B+ (ADC1) |
| Libres | 6, 7 | IO3 (démarrage), IO43 (journal de démarrage) et IO44 à éviter |

Boutons auxiliaires : P0 à P3 d'un PCF8574 (contact vers GND), détecté au démarrage.

Points à vérifier sur ta carte :
- **5 V du joystick** : en hôte, c'est la carte qui alimente la prise USB-C. Mesure si la
  broche 5V est reliée directement au VBUS de la prise ou à travers une diode. Avec une diode,
  il faut un adaptateur OTG avec entrée d'alimentation, ou ponter la diode.
- **Module ELRS** : il tire jusqu'à 1 A selon la puissance d'émission. Prévois un 5 V solide
  (élévateur depuis la batterie 1S, sur la broche 5V), et vérifie l'ordre des broches de ton module.
- **Brochage** des clones : comparer avec la sérigraphie de la carte.

## Câblage (ESP32-S3 DevKitC-1 N16R8)

| Fonction | GPIO | Remarque |
|---|---|---|
| I2C SDA / SCL | 8 / 9 | OLED (0x3C) + ADS1115 (0x48) |
| Croix : haut, bas, gauche, droite, OK | 5, 6, 7, 15, 16 | bouton entre GPIO et GND |
| Boutons auxiliaires 1 à 4 | 17, 18, 21, 47 | bouton entre GPIO et GND |
| Potentiomètres 1 et 2 | 1, 2 | curseur sur le GPIO, extrémités sur 3V3 et GND |
| Mesure batterie (plus tard) | 4 | pont diviseur |
| USB D− / D+ (joystick) | 19 / 20 | voir ci-dessous |
| *Réservé* nRF24L01 | SCK 12, MOSI 11, MISO 13, CSN 10, CE 14 | étape suivante |
| *Réservé* sortie CRSF | 39 | un seul fil, half-duplex |

### Brancher le joystick

Le plus simple est une **prise USB-A femelle** (petit module à souder) câblée ainsi :

| Prise USB-A | ESP32-S3 |
|---|---|
| VBUS | 5V |
| D− | GPIO19 |
| D+ | GPIO20 |
| GND | GND |

La carte est alimentée et programmée par la prise **« COM »**, qui garde aussi la console série.
**Ne rien brancher sur la prise « USB »** de la carte : elle est reliée aux mêmes GPIO19/20.

Le 5V de la carte vient de la prise COM à travers une diode (environ 4,7 V). Ça suffit
pour un joystick (quelques dizaines de mA). Les joysticks USB sont en Low ou Full-Speed, ce
que gère l'ESP32-S3. Les manettes Xbox (XInput) ne sont pas en HID et ne marcheront pas telles quelles.

### Écran

Les OLED 1,3" sont presque toujours des **SH1106**. Si l'image est décalée de 2 pixels
ou brouillée, c'est un SSD1306 : mettre `OLED_IS_SH1106` à `0` dans `pins.h`.

## Compiler et flasher

```bash
cd controller
pio run -e esp32-s3-devkitc-1 -t upload -t monitor   # DevKitC-1
pio run -e supermini -t upload                       # S3 Super Mini (maintenir BOOT au branchement)
```

Les deux firmwares sont aussi compilés par GitHub Actions et proposés sur la page de flash du site.

Au premier `pio run`, PlatformIO télécharge ESP-IDF et le composant `espressif/usb_host_hid`.
ESP-IDF 5.2 ou plus récent est nécessaire (nouveau pilote I2C).

## Organisation du code

| Fichier | Rôle |
|---|---|
| `main.c` | bus I2C, démarrage des modules |
| `usb_joystick.c` | pile USB hôte, connexion/déconnexion, choix de l'interface HID |
| `hid_parser.c` | analyse du descripteur HID et décodage des rapports |
| `local_inputs.c` | boutons (anti-rebond), potentiomètres, ADS1115 — scrutation toutes les 2 ms |
| `oled.c` | pilote SH1106/SSD1306 et dessin (texte 5×7, rectangles, barres) |
| `ui.c` | pages de l'écran |
| `channels.c` | mixage des entrées en 16 voies CRSF, armement, configuration en NVS |
| `espnow_link.c` | Wi-Fi + ESP-NOW : envoi 100 Hz, télémétrie, apprentissage de la MAC du robot |
| `ble_config.c` | service BLE de configuration (NimBLE), activé seulement désarmée |
| `../common/espnow_proto.h` | format des paquets, partagé avec le robot |

Les tâches USB tournent sur le cœur 0. Les entrées locales, l'interface et l'envoi ESP-NOW
sont sur le cœur 1.

## Suite prévue

1. **Côté robot** : réception ESP-NOW dans MecanumDuino, télémétrie batterie.
2. **Menu** sur l'OLED (croix + OK) : source et inversion de chaque voie, calibration,
   trims, canal et phrase d'appairage, le tout enregistré en NVS.
3. **Sortie CRSF** vers un module ELRS.
4. **nRF24L01**.
