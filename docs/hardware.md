# Matériel

## Brochage (carte V2)

Source de vérité : [`include/pins_config.h`](../include/pins_config.h). Plan de la carte :
ProtoBoardDesigner, circuit « 4x4 Rover S3 DevKit N16R8 ».

| Fonction | GPIO |
|----------|------|
| ELRS : TX ESP32 → RX récepteur / RX ESP32 ← TX récepteur (UART1) | 43 / 44 |
| VTX RX / TX (UART2) | 40 / 39 |
| Lidar TX → RX ESP32 (UART0) | 48 |
| Console / flash (USB natif, prise « USB ») | 19 / 20 |
| I2C SDA / SCL | 21 / 47 |
| LEDs RGB (WS2812) | 38 |
| Servos caméra pan / tilt (LEDC 50 Hz) | 2 / 42 |
| Batterie (ADC, pont 100 kΩ / 22 kΩ, ×5,545) | 1 |
| Libres | 14, 41 (et 0, 45 : strapping) |

| Moteur | IN1 | IN2 | Enc A | Enc B |
|--------|-----|-----|-------|-------|
| M1 | 4  | 5  | 6  | 7  |
| M2 | 13 | 12 | 11 | 10 |
| M3 | 9  | 46 | 3  | 8  |
| M4 | 15 | 16 | 17 | 18 |

Alimentations : 5 V (BEC) pour lidar, ELRS, VTX, WS2812 et servos caméra ; 3,3 V de la DevKit
pour les cartes moteur (VCC) et l'I2C ; masses communes.

## Cartes moteur : WeAct « Brush Motor Driver V1 » (AT8236)

- Moteur : VM/COM sur la batterie 3S (carte 5,5–26 V).
- Connecteur de commande : VCC = niveau logique, **3,3 V** (les signaux d'encodeur CHA/CHB sortent
  alors en 3,3 V). IN1/IN2 ont un tirage interne vers la masse (~100 kΩ) : moteurs arrêtés au boot.
- **ISET** = consigne de courant (VREF de l'AT8236), tirée à VCC sur la carte : non reliée,
  limite ≈ VREF / (10 × 0,1 Ω) ≈ 3,3 A.
- Firmware : PWM 20 kHz sur IN1/IN2 par le MCPWM (`lib/ESPDCMotor`), décroissance lente
  (un côté à 1, l'autre en PWM), arrêt = IN1 = IN2 = 0. Si les deux restent à 0 plus de ~1 ms,
  l'AT8236 se met en veille (réveil ~1 ms) : sans effet en marche, le PWM ne reste jamais à 0.
- En V1, la vitesse passait en PWM sur ISET (en fait une limite de courant) : `MOTOR_MAXSPEED`
  est désormais un rapport cyclique (128 = 50 %).

## PCA9685 (I2C 0x40, SDA 21 / SCL 47)

| Sortie | Servo |
|--------|-------|
| 0 à 5 | articulations 1 à 6 du bras |
| 8–15 | libres |

Servos caméra : numéros 6 (pan) et 7 (tilt) dans l'API `servos.h`, mais sur des **GPIO directes**
(2 et 42, LEDC 50 Hz) : ils marchent même sans PCA9685.

Code : `include/servos.h`, `src/servos.cpp` (pilote direct, 50 Hz, impulsions bornées à
500–2500 µs par défaut, à affiner par servo avec `servo_set_limits`). Au démarrage aucun
servo n'est commandé : pas d'impulsion tant qu'on n'appelle pas `servo_write_*`.
Alimenter le VCC du module en 3,3 V (logique I2C) et V+ avec l'alimentation servos dédiée.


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
Branchement sur l'ESP32 : **TX du lidar → GPIO48** (UART0, réception seule), GND commun,
lidar alimenté en 5 V. Vérifier que le TX du lidar sort du 3,3 V (sinon pont diviseur).
L'UART0 est libre parce que la console passe par l'USB natif (`ARDUINO_USB_CDC_ON_BOOT=1`) :
brancher le PC sur la prise « USB » de la carte, plus sur « UART ». Selon la révision de la
DevKit, la LED RGB intégrée est sur GPIO48 : elle peut clignoter avec les données du lidar.
Le TX du lidar peut aussi aller en parallèle sur l'adaptateur USB-série du PC (visualiseur).

Firmware : `src/lidar.cpp` (même décodeur, correction d'angle X2, minimum par degré sur le
dernier tour), commande `lidar` du mode test, `GET /api/lidar` (360 distances en mm).

## GPIO restants
- **14, 41** : libres. **0, 45** : strapping (0 = bouton BOOT), à éviter.
- **19 / 20** : USB natif (console), ne pas utiliser.
- **35–37** : PSRAM octale, interdit. 22–34 : flash/PSRAM, non sorties.
- Pour plus d'entrées/sorties : sorties 8–15 du PCA9685, expandeur I2C (MCP23017, PCF8574),
  capteurs I2C (ToF VL53L0X, INA219).

## Points connus

- **ELRS sur 43/44** : ces broches sont aussi reliées à la puce USB-série de la prise « UART ».
  Sur 44, la sortie de cette puce fait face au TX du récepteur. À tester **prise « UART »
  débranchée** (commande `crsf` du mode test). En cas de souci : passer l'ELRS sur 14/41
  (changer `UART1_RX_PIN` / `UART1_TX_PIN`). Au démarrage, la ROM envoie ses messages sur 43
  (RX du récepteur) : sans conséquence. Le firmware configure le lidar (UART0) avant l'ELRS
  pour que l'UART1 garde bien la sortie 43.
- **Broches de strapping utilisées** : 3 (enc A de M3) et 46 (IN2 de M3) sont lues au reset
  mais sans effet ici (46 ne compte qu'avec le bouton BOOT, 3 seulement si l'eFuse JTAG est
  programmée : `STRAP_JTAG_SEL` = False). 45 et 0 ne sont plus utilisées.
- **Moteurs au boot** : les entrées IN1/IN2 de l'AT8236 sont tirées à 0 (~100 kΩ) et le firmware
  les met à 0 en tout premier (`mecanum_begin()`) : pas de démarrage intempestif.
- **Sens des moteurs et encodeurs** : réglables sans recompiler et gardés dans le robot.
  Robot sur cale, en mode test série : `motor n 120` doit faire tourner la roue n dans le sens
  qui fait avancer le robot, et `enc` doit montrer son compteur qui augmente ; sinon `dir n`
  (moteur) ou `encdir n` (encodeur), `dir` pour voir l'état. Même chose dans l'app tablette
  (Réglages → Moteurs, bouton « Essayer »). D'après le mixage : M1 avant gauche, M2 arrière
  gauche, M3 arrière droite, M4 avant droite. Valeurs par défaut : `MOTOR_INVERT_DEFAULT` et
  `ENCODER_INVERT_DEFAULT` dans `include/config.h`.
- **Batterie** : coefficient théorique 5,545 (122/22) ; lecture via `analogReadMilliVolts`
  (étalonnage d'usine de l'ADC). Ajuster `BATTERY_COEFFICIENT` au multimètre.
- **GPIO35–37 sont réservés à la PSRAM octale** sur un N16R8 : ne pas les utiliser.

![Principe des roues mecanum](Mecanum_wheel_control_principle.png)

## Lire les eFuses

`espefuse` fourni avec PlatformIO plante (`bitstring` 5.0 trop récent). Contournement :

```sh
python3 -m venv /tmp/efuse-venv && /tmp/efuse-venv/bin/pip install esptool "bitstring<5"
/tmp/efuse-venv/bin/espefuse --chip esp32s3 --port /dev/ttyACM0 summary
```
