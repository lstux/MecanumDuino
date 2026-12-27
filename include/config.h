#pragma once

#define USE_ALFREDO_CRSF

#define MONITOR_BAUDRATE 115200
//#define CRSF_BAUDRATE    420000
#define VTX_BAUDRATE     115200

#define TELEMETRY_INTERVAL_MS 500

// Voies radio (1 = premiere voie)
#define CH_ROLL     1
#define CH_PITCH    2
#define CH_THROTTLE 3
#define CH_YAW      4
#define CH_ARM      5
#define CH_ARM_THRESHOLD 1700

// Telecommande ESP-NOW (dossier controller/) : memes valeurs des deux cotes
#define ESPNOW_CHANNEL       1                // canal Wi-Fi, aussi utilise par le point d'acces
#define ESPNOW_BIND_PHRASE   "mecanumduino"   // phrase d'appairage

// Wi-Fi / web
#define WIFI_RADIO_WAIT_MS   5000   // sans lien radio apres ce delai au boot, le Wi-Fi demarre
#define WIFI_STA_TIMEOUT_MS  15000  // essai des reseaux connus avant de passer en point d'acces
#define WIFI_MAX_NETWORKS    5
#define WIFI_HOSTNAME        "mecanum"         // http://mecanum.local
#define WIFI_AP_SSID_PREFIX  "MecanumDuino-"   // + 4 derniers chiffres hexa de l'adresse MAC
#define WIFI_AP_PASSWORD     "mecanumduino"    // 8 caracteres minimum
#define WEB_CMD_TIMEOUT_MS   300    // sans commande web : moteurs arretes
#define WEB_DISARM_MS        2000   // sans commande web : desarmement

#define NBLEDS 32

// Sens des moteurs et des encodeurs : valeurs par defaut (bit 0 = M1 ... bit 3 = M4), modifiables
// sans recompiler (mode test « dir » / « encdir », ou app tablette > Reglages > Moteurs) et gardees en NVS.
#define MOTOR_INVERT_DEFAULT   0b0011  // repris de la V1 : M1 et M2 inverses
#define ENCODER_INVERT_DEFAULT 0b0000
#define MOTOR_TEST_SPEED       120     // essai d'une roue depuis l'app (sur 255)
#define MOTOR_TEST_MS          700
#define MOTOR_MAXSPEED 128 // sur 255 : rapport cyclique max sur IN1/IN2 (50 %). En V1, la meme valeur reglait la limite de courant via ISET.

// PCA9685 (servos du bras + pan/tilt camera)
#define PCA9685_ADDR   0x40
#define PCA9685_OSC_HZ 25000000 // oscillateur interne, ~+-5% selon les puces
#define SERVO_FREQ_HZ  50
#define SERVO_DEFAULT_MIN_US 500
#define SERVO_DEFAULT_MAX_US 2500

#define BATTERY_COEFFICIENT  5.545 // pont 100k/22k = 122/22 (theorique) : a etalonner au multimetre
#define BATTERY_TYPE_LIPO    1
#define BATTERY_TYPE_LIION   2
#define BATTERY_TYPE         BATTERY_TYPE_LIION

#if BATTERY_TYPE == BATTERY_TYPE_LIION
  #define BATTERY_FULLVOLTAGE  12.6 // 3S LiIon full voltage (4.2V per cell)
  #define BATTERY_LOWVOLTAGE   10.5 // 3S LiIon empty voltage (3.5V per cell)
  #define BATTERY_EMPTYVOLTAGE 9.6  // 3S LiIon empty voltage (3.2V per cell)
#else
  #define BATTERY_FULLVOLTAGE  12.6 // 3S LiPo full voltage (4.2V per cell)
  #define BATTERY_LOWVOLTAGE   10.8 // 3S LiPo low voltage (3.6V per cell)
  #define BATTERY_EMPTYVOLTAGE 10.2 // 3S LiPo empty voltage (3.4V per cell)
#endif

// Lidar YDLidar X2 (UART0, RX seul)
#define LIDAR_BAUDRATE         115200
#define LIDAR_ANGLE_CORRECTION 1   // correction d'angle des lidars a triangulation (doc YDLidar X2)
#define LIDAR_FRONT_HALF_DEG   30  // secteur "devant" : +/- degres autour de 0
