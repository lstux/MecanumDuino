# Matériel

## Brochage actuel (carte proto)

Source de vérité : [`include/pins_config.h`](../include/pins_config.h).

| Fonction | GPIO |
|----------|------|
| ELRS RX / TX (UART1) | 16 / 17 |
| VTX RX / TX (UART2) | 18 / 8 |
| Lidar TX → RX ESP32 (UART0) | 46 |
| Console / flash (USB natif, prise « USB ») | 19 / 20 |
| I2C SDA / SCL | 45 / 0 |
| LEDs RGB (WS2812) | 38 |
| Batterie (ADC, pont diviseur ×6) | 9 |

| Moteur | ISET (PWM) | IN1 | IN2 | Enc A | Enc B |
|--------|-----------|-----|-----|-------|-------|
| M1 | 4  | 5  | 6  | 7  | 15 |
| M2 | 14 | 13 | 12 | 11 | 10 |
| M3 | 3  | 39 | 21 | 47 | 48 |
| M4 | 1  | 2  | 42 | 41 | 40 |

## PCA9685 (I2C 0x40, SDA 45 / SCL 0)

| Sortie | Servo |
|--------|-------|
| 0 à 5 | articulations 1 à 6 du bras |
| 6 | caméra pan |
| 7 | caméra tilt |

Code : `include/servos.h`, `src/servos.cpp` (pilote direct, 50 Hz, impulsions bornées à
500–2500 µs par défaut, à affiner par servo avec `servo_set_limits`). Au démarrage aucun
servo n'est commandé : pas d'impulsion tant qu'on n'appelle pas `servo_write_*`.
Alimenter le VCC du module en 3,3 V (logique I2C) et V+ avec l'alimentation servos dédiée.

Driver moteur : modèle à identifier (plus de L298N sur ce montage).

## Lidar

Identifié par écoute de sa sortie série (2026-11-06) : **protocole YDLidar** (X2/X2L ou
compatible). 115200 bauds 8N1, émet en continu sans commande ni contrôle moteur.
Environ 10 tours/s, ~250 points valides par tour (~1,4°), portée observée 0,25–4,6 m.

Trame (little endian) : `AA 55 | CT | LSN | FSA | LSA | CS | LSN × Si`
- `CT` bit 0 = début de tour (trame à 1 échantillon)
- angle = `(FSA >> 1) / 64` °, interpolé jusqu'à `LSA` sur les LSN échantillons
- distance = `Si / 4` mm, 0 = pas de mesure
- `CS` = XOR des mots 16 bits `0x55AA, FSA, (LSN<<8)|CT, LSA, Si...`

Outils PC :
- `tools/lidar_viewer.html` : vue temps réel dans Chrome/Chromium (Web Serial), secteur avant,
  rémanence, export CSV, relecture d'une capture brute.
- Page web du robot, onglet Lidar : vue radar temps réel (`/api/lidar`), secteur avant.
- `tools/lidar_ydlidar.py` : stats par tour, `--svg scan.svg`, `--raw capture.bin`.
Branchement sur l'ESP32 : **TX du lidar → GPIO46** (UART0, réception seule), GND commun,
lidar alimenté en 5 V. Vérifier que le TX du lidar sort du 3,3 V (sinon pont diviseur).
L'UART0 est libre parce que la console passe par l'USB natif (`ARDUINO_USB_CDC_ON_BOOT=1`) :
brancher le PC sur la prise « USB » de la carte, plus sur « UART ». GPIO44 (RX0 par défaut) reste
reliée à la puce USB-série de la prise « UART » : ne pas l'utiliser pour le lidar.
Le TX du lidar peut aussi aller en parallèle sur l'adaptateur USB-série du PC (visualiseur).

Firmware : `src/lidar.cpp` (même décodeur, correction d'angle X2, minimum par degré sur le
dernier tour), commande `lidar` du mode test, `GET /api/lidar` (360 distances en mm).

## GPIO restants
- **19 / 20** : USB natif (console), ne pas utiliser.
- **43 / 44** : UART0 par défaut, reliées à la puce USB-série de la prise « UART » ; 43 utilisable
  en entrée à la rigueur.
- **35–37** : PSRAM octale, interdit. 22–34 : flash/PSRAM, non sorties.
- Pour plus d'entrées/sorties : sorties 8–15 du PCA9685, expandeur I2C (MCP23017, PCF8574),
  capteurs I2C (ToF VL53L0X, INA219).

## Points connus

- **M3 tournait à la mise sous tension** : il était câblé sur GPIO19/20 (D-/D+ de
  l'USB natif, actifs dès le boot). Déplacé sur 3 (ISET) et 39 (IN1) ; 19/20 servent
  maintenant à la console USB. Conseillé : pull-down 10 kΩ sur chaque ISET pour
  garder les moteurs coupés pendant le boot.
- **GPIO45 (SDA) est une broche de strapping** (tension VDD_SPI), mais sans risque
  sur cette carte : eFuses lues le 2026-11-06, `VDD_SPI_FORCE` = True et
  `VDD_SPI_TIEH` = 3,3 V, donc la tension de la flash est forcée à 3,3 V et le niveau
  de GPIO45 au boot est ignoré. Un pull-up I2C (PCA9685) ne peut pas bloquer le boot.
  À refaire si la carte est remplacée.
- **GPIO0 (SCL) et GPIO3 (M3 ISET) sont des broches de strapping** sans effet ici
  (pull-up OK sur GPIO0 ; `STRAP_JTAG_SEL` = False, donc GPIO3 est libre).
- **GPIO35–37 sont réservés à la PSRAM octale** sur un N16R8 : ne pas les utiliser.
  Le pan/tilt caméra passera par le PCA9685.

![Principe des roues mecanum](Mecanum_wheel_control_principle.png)

## Lire les eFuses

`espefuse` fourni avec PlatformIO plante (`bitstring` 5.0 trop récent). Contournement :

```sh
python3 -m venv /tmp/efuse-venv && /tmp/efuse-venv/bin/pip install esptool "bitstring<5"
/tmp/efuse-venv/bin/espefuse --chip esp32s3 --port /dev/ttyACM0 summary
```
