#pragma once

// Brochage carte V2 (plan ProtoBoardDesigner « 4x4 Rover S3 DevKit N16R8 »).
// Source de verite pour le firmware ; tableaux dans docs/hardware.md.

// ELRS : TX ESP32 -> RX recepteur (43), TX recepteur -> RX ESP32 (44). UART1.
// 43/44 sont aussi reliees a la puce USB-serie de la prise « UART » de la DevKit :
// tester la liaison prise « UART » debranchee (cf. docs/hardware.md).
#define UART1_RX_PIN 44
#define UART1_TX_PIN 43

// Video system (HDZero/Walksnail..) : UART2
#define UART2_RX_PIN 40
#define UART2_TX_PIN 39

// Lidar : TX du lidar -> GPIO48 (UART0, reception seule).
// Selon la revision de la DevKit, la LED RGB integree est sur 48 : elle peut clignoter.
#define LIDAR_RX_PIN 48

#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 47

#define RGB_LED_PIN 38

// Servos camera, pilotes directement (LEDC 50 Hz). Le bras reste sur le PCA9685.
#define CAM_PAN_PIN  2
#define CAM_TILT_PIN 42

// Cartes WeAct « Brush Motor Driver V1 » (AT8236) : vitesse en PWM sur IN1/IN2 (MCPWM).
// ISET (consigne de courant) non reliee : tiree a VCC sur la carte, ~3,3 A max avec VCC = 3,3 V.
#define MOTOR1_IN1_PIN  4
#define MOTOR1_IN2_PIN  5
#define MOTOR1_CHA_PIN  6
#define MOTOR1_CHB_PIN  7

#define MOTOR2_IN1_PIN  13
#define MOTOR2_IN2_PIN  12
#define MOTOR2_CHA_PIN  11
#define MOTOR2_CHB_PIN  10

// 3 et 46 sont des broches de strapping, sans effet ici (cf. docs/hardware.md)
#define MOTOR3_IN1_PIN  9
#define MOTOR3_IN2_PIN  46
#define MOTOR3_CHA_PIN  3
#define MOTOR3_CHB_PIN  8

#define MOTOR4_IN1_PIN  15
#define MOTOR4_IN2_PIN  16
#define MOTOR4_CHA_PIN  17
#define MOTOR4_CHB_PIN  18

// Batterie : pont 100 kOhm (batterie) / 22 kOhm (masse) -> x5,545 ; 12,6 V donnent 2,27 V
#define BATTERY_PIN 1
