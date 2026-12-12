// Brochage de la télécommande, selon la carte (choisie par l'environnement PlatformIO) :
//   BOARD_S3_DEVKITC1  : ESP32-S3 DevKitC-1 N16R8 (env esp32-s3-devkitc-1)
//   BOARD_S3_SUPERMINI : ESP32-S3 Super Mini (env supermini)
// Une broche à PIN_NONE n'est pas câblée.
#pragma once

#define PIN_NONE           (-1)

#if defined(BOARD_S3_SUPERMINI)
// ---------------------------------------------------------------------------------------------
// ESP32-S3 Super Mini (ESP32-S3FH4R2 : 4 Mo de flash, 2 Mo de PSRAM quad, non utilisée)
//
// Le joystick se branche sur la prise USB-C de la carte (adaptateur OTG) : GPIO19/20 ne sortent
// sur aucune broche. Console sur l'UART0 (IO43 TX / IO44 RX) avec un adaptateur USB-série.
// Brochage choisi pour câbler sur plaque à pastilles sans croisement : voir le plan
// docs/telecommande-supermini.json (ProtoBoardDesigner) et controller/README.md.
//
// Broches à éviter : 0, 3, 45, 46 (démarrage), 43 (journal de démarrage), 48 (LED RGB),
// 11 à 13 pour une mesure analogique (ADC2, pris par le Wi-Fi/ESP-NOW).
// ---------------------------------------------------------------------------------------------
#define BOARD_NAME         "S3 Super Mini"

#define PIN_I2C_SDA        4
#define PIN_I2C_SCL        5

// L'écran est monté tête en bas sur le plan (broches vers le S3) : image retournée
#define OLED_ROTATE_180    1

// Croix 5 directions (contact vers GND, pull-up interne)
#define PIN_BTN_UP         10
#define PIN_BTN_DOWN       9
#define PIN_BTN_LEFT       12
#define PIN_BTN_RIGHT      8
#define PIN_BTN_OK         11

// Boutons auxiliaires : sur l'extension d'E/S I2C (PCF8574, P0 à P3) si elle est présente
#define PIN_AUX1           PIN_NONE
#define PIN_AUX2           PIN_NONE
#define PIN_AUX3           PIN_NONE
#define PIN_AUX4           PIN_NONE

// Pas de potentiomètre sur l'ADC interne : utiliser l'ADS1115
#define PIN_POT1           PIN_NONE
#define PIN_POT2           PIN_NONE

// Options
#define PIN_VBAT           1      // pont diviseur 100k/100k depuis B+ (pas encore utilisé)
#define PIN_EXP_INT        2      // INT du PCF8574 (facultatif : sinon lecture périodique)
#define PIN_CRSF           13     // sortie CRSF vers module ELRS, un seul fil (étape suivante)

#elif defined(BOARD_S3_DEVKITC1)
// ---------------------------------------------------------------------------------------------
// ESP32-S3 DevKitC-1 N16R8
//
// Broches à éviter : 0, 3, 45, 46 (démarrage), 19/20 (USB OTG, joystick), 26 à 32 (flash),
// 33 à 37 (PSRAM octale), 43/44 (console, prise « COM »).
// ---------------------------------------------------------------------------------------------
#define BOARD_NAME         "S3 DevKitC-1"

#define PIN_I2C_SDA        8
#define PIN_I2C_SCL        9
#define OLED_ROTATE_180    0

#define PIN_BTN_UP         5
#define PIN_BTN_DOWN       6
#define PIN_BTN_LEFT       7
#define PIN_BTN_RIGHT      15
#define PIN_BTN_OK         16

#define PIN_AUX1           17
#define PIN_AUX2           18
#define PIN_AUX3           21
#define PIN_AUX4           47

// ADC1 uniquement : l'ADC2 est pris par le Wi-Fi/ESP-NOW
#define PIN_POT1           1
#define PIN_POT2           2

#define PIN_VBAT           4      // pont diviseur batterie (pas encore utilisé)
#define PIN_EXP_INT        PIN_NONE
#define PIN_CRSF           39     // sortie CRSF vers module ELRS (étape suivante)
// Réservé nRF24L01 (SPI2) : SCK 12, MOSI 11, MISO 13, CSN 10, CE 14 ; buzzer : 42

#else
#error "Carte non définie : compiler avec -DBOARD_S3_DEVKITC1 ou -DBOARD_S3_SUPERMINI (platformio.ini)"
#endif

// --- Commun : bus I2C partagé (écran OLED, ADS1115, extension d'E/S) ---
#define I2C_FREQ_HZ        400000
#define OLED_I2C_ADDR      0x3C
#define ADS1115_I2C_ADDR   0x48   // ADDR relié à GND
#define PCF8574_I2C_ADDR   0x20   // A0..A2 à GND (0x38 pour un PCF8574A)

// Contrôleur de l'écran : les OLED 1,3" sont presque toujours des SH1106.
// Mettre 0 pour un SSD1306 (0,96" en général).
#define OLED_IS_SH1106     1

// --- Liaison ESP-NOW vers MecanumDuino ---
// Canal Wi-Fi fixe, identique côté robot.
#define ESPNOW_CHANNEL       1
// Phrase d'appairage : son hash FNV-1a donne le bind_id, il doit être le même côté robot.
#define ESPNOW_BIND_PHRASE   "mecanumduino"
