// Brochage de la télécommande — ESP32-S3 DevKitC-1 N16R8
//
// Broches à éviter sur cette carte :
//   0, 3, 45, 46 : broches de démarrage (strapping)
//   19, 20       : USB OTG (D-/D+) -> réservées au joystick USB
//   26..32       : flash SPI
//   33..37       : PSRAM octale (version R8)
//   43, 44       : UART0 = console (prise « COM »)
#pragma once

// --- Bus I2C partagé : écran OLED + ADS1115 ---
#define PIN_I2C_SDA        8
#define PIN_I2C_SCL        9
#define I2C_FREQ_HZ        400000

#define OLED_I2C_ADDR      0x3C
#define ADS1115_I2C_ADDR   0x48   // ADDR relié à GND

// Contrôleur de l'écran : les OLED 1,3" sont presque toujours des SH1106.
// Mettre 0 pour un SSD1306 (0,96" en général).
#define OLED_IS_SH1106     1

// --- Croix de navigation 5 directions (contact vers GND, pull-up interne) ---
#define PIN_BTN_UP         5
#define PIN_BTN_DOWN       6
#define PIN_BTN_LEFT       7
#define PIN_BTN_RIGHT      15
#define PIN_BTN_OK         16

// --- Boutons / interrupteurs supplémentaires (contact vers GND) ---
#define PIN_AUX1           17
#define PIN_AUX2           18
#define PIN_AUX3           21
#define PIN_AUX4           47

// --- Potentiomètres (ADC1 uniquement : l'ADC2 est pris par le Wi-Fi/ESP-NOW) ---
#define PIN_POT1           1
#define PIN_POT2           2
#define PIN_VBAT           4      // pont diviseur batterie (pas encore utilisé)

// --- Réservé pour les étapes suivantes ---
// nRF24L01 (SPI2) : SCK 12, MOSI 11, MISO 13, CSN 10, CE 14
// Sortie CRSF vers module ELRS (UART1, un seul fil, half-duplex) : 39
// Buzzer : 42

// --- Liaison ESP-NOW vers MecanumDuino ---
// Canal Wi-Fi fixe, identique côté robot.
#define ESPNOW_CHANNEL       1
// Phrase d'appairage : son hash FNV-1a donne le bind_id, il doit être le même côté robot.
#define ESPNOW_BIND_PHRASE   "mecanumduino"
