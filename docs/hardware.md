# Matériel

## Brochage actuel (carte proto)

Source de vérité : [`include/pins_config.h`](../include/pins_config.h).

| Fonction | GPIO |
|----------|------|
| ELRS RX / TX (UART1) | 16 / 17 |
| VTX RX / TX (UART2) | 18 / 8 |
| I2C SDA / SCL | 45 / 0 |
| LEDs RGB (WS2812) | 38 |
| Batterie (ADC, pont diviseur ×6) | 9 |

| Moteur | ISET (PWM) | IN1 | IN2 | Enc A | Enc B |
|--------|-----------|-----|-----|-------|-------|
| M1 | 4  | 5  | 6  | 7  | 15 |
| M2 | 14 | 13 | 12 | 11 | 10 |
| M3 | 3  | 39 | 21 | 47 | 48 |
| M4 | 1  | 2  | 42 | 41 | 40 |

Driver moteur : modèle à identifier (plus de L298N sur ce montage).

## Points connus

- **M3 tournait à la mise sous tension** : il était câblé sur GPIO19/20 (D-/D+ de
  l'USB natif, actifs dès le boot). Déplacé sur 3 (ISET) et 39 (IN1) ; 19/20 sont
  de nouveau libres pour l'USB. Conseillé : pull-down 10 kΩ sur chaque ISET pour
  garder les moteurs coupés pendant le boot.
- **GPIO45 (SDA) est une broche de strapping** (tension VDD_SPI) : un pull-up I2C
  externe (ex. module PCA9685) peut empêcher le boot. À vérifier avant d'ajouter le bras.
- **GPIO0 (SCL) et GPIO3 (M3 ISET) sont des broches de strapping** sans effet ici
  (pull-up OK sur GPIO0, GPIO3 ne compte que si l'eFuse JTAG_SEL est brûlé).
- **GPIO35–37 sont réservés à la PSRAM octale** sur un N16R8 : ne pas les utiliser.
  Le pan/tilt caméra passera par le PCA9685.

![Principe des roues mecanum](Mecanum_wheel_control_principle.png)
