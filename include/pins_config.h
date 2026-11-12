#pragma once

// ELRS receiver
#define UART1_RX_PIN 16
#define UART1_TX_PIN 17

// Video system (HDZero/Walksnail..)
#define UART2_RX_PIN 18
#define UART2_TX_PIN 8

// Lidar : TX du lidar -> GPIO46 (UART0, reception seule). GPIO46 est une broche de strapping,
// sans effet au boot tant que GPIO0 est a 1 : ok en entree.
#define LIDAR_RX_PIN 46

#define I2C_SDA_PIN 45
#define I2C_SCL_PIN 0

#define RGB_LED_PIN 38

#define MOTOR1_ISET_PIN 4
#define MOTOR1_IN1_PIN  5
#define MOTOR1_IN2_PIN  6
#define MOTOR1_CHA_PIN  7
#define MOTOR1_CHB_PIN  15

#define MOTOR2_ISET_PIN 14
#define MOTOR2_IN1_PIN  13
#define MOTOR2_IN2_PIN  12
#define MOTOR2_CHA_PIN  11
#define MOTOR2_CHB_PIN  10

// 19/20 = USB D-/D+ : actives au boot, faisaient tourner M3 a la mise sous tension
#define MOTOR3_ISET_PIN 3
#define MOTOR3_IN1_PIN  39
#define MOTOR3_IN2_PIN  21
#define MOTOR3_CHA_PIN  47
#define MOTOR3_CHB_PIN  48

#define MOTOR4_ISET_PIN 1
#define MOTOR4_IN1_PIN  2
#define MOTOR4_IN2_PIN  42
#define MOTOR4_CHA_PIN  41
#define MOTOR4_CHB_PIN  40

#define BATTERY_PIN 9
