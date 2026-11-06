#pragma once

#define USE_ALFREDO_CRSF

#define MONITOR_BAUDRATE 115200
//#define CRSF_BAUDRATE    420000
#define VTX_BAUDRATE     115200

#define TELEMETRY_INTERVAL_MS 500

#define NBLEDS 32

#define MOTOR_MAXSPEED 20

// PCA9685 (servos du bras + pan/tilt camera)
#define PCA9685_ADDR   0x40
#define PCA9685_OSC_HZ 25000000 // oscillateur interne, ~+-5% selon les puces
#define SERVO_FREQ_HZ  50
#define SERVO_DEFAULT_MIN_US 500
#define SERVO_DEFAULT_MAX_US 2500

#define BATTERY_COEFFICIENT  6.00 //(~= 267.2 / 46.1, Voltage divider ratio)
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
