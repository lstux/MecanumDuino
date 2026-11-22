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
- **Écran OLED 1,3" SH1106** 128×64 en I2C, 3 pages qu'on parcourt avec GAUCHE / DROITE :
  1. joystick USB : deux repères X/Y, barres pour les axes en plus, chapeau, grille des boutons ;
  2. entrées locales : potentiomètres, ADS1115, croix, boutons auxiliaires ;
  3. infos : nom, VID:PID, nombre d'axes et de boutons, rapports/s.

Au branchement du joystick, la console série (prise « COM ») affiche son descripteur HID
en hexadécimal et la position de chaque axe. Pratique pour vérifier ce que le manche annonce.

## Câblage (ESP32-S3 DevKitC-1 N16R8)

Tout est modifiable dans [`src/pins.h`](src/pins.h).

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
pio run -t upload -t monitor
```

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

Les tâches USB tournent sur le cœur 0. Les entrées locales et l'interface sont sur le cœur 1,
qui accueillera aussi les sorties radio.

## Suite prévue

1. **Mixage** : 16 voies au format CRSF (172…1811), choix de la source de chaque voie
   (axe USB, manche ADS1115, potentiomètre, bouton), inversion, trims, courbes. Le tout réglable
   dans un menu sur l'OLED (croix + OK) et enregistré en NVS.
2. **ESP-NOW** : envoi des 16 voies à MecanumDuino (appairage par adresse MAC, failsafe
   côté robot si plus de trame), retour de télémétrie (batterie).
3. **Sortie CRSF** vers un module ELRS.
4. **nRF24L01**.
