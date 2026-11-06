#include "pins_config.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>
#include <AlfredoCRSF.h>

#include "battery.h"
#include "leds.h"
#include "mecanum_wheels.h"
#include "servos.h"
#include "telemetry.h"
#include "test_mode.h"

#define ROLL_CHANNEL     1
#define PITCH_CHANNEL    2
#define THROTTLE_CHANNEL 3
#define YAW_CHANNEL      4
#define ARM_CHANNEL      5

HardwareSerial SerialCRSF(1);
AlfredoCRSF crsf;

HardwareSerial SerialVTX(2);

void setup() {
  // En premier : mettre les ponts en H a l'arret avant tout delai d'init
  mecanum_begin();

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Serial.begin(MONITOR_BAUDRATE);
  Serial.println("Setup started");

  Serial.printf("PCA9685 (0x%02X): %s\n", PCA9685_ADDR, servos_begin() ? "OK" : "absent");

  pinMode(BATTERY_PIN, INPUT);
  Serial.printf("Battery voltage: %.2f V\n", battery_voltage());

  leds_begin();
  leds_fill(255, 63, 20);
  delay(200);

  SerialCRSF.begin(CRSF_BAUDRATE, SERIAL_8N1, UART1_RX_PIN, UART1_TX_PIN);
  if (!SerialCRSF) while (1) Serial.println("Invalid crsfSerial configuration");
  crsf.begin(SerialCRSF);
  leds_fill(127, 127, 20);
  delay(200);

  SerialVTX.begin(VTX_BAUDRATE, SERIAL_8N1, UART2_RX_PIN, UART2_TX_PIN);
  leds_fill(63, 192, 127);
  delay(200);

  leds_fill(0, 255, 20);
  delay(200);

  Serial.println("Setup completed - tapez 'test' pour le mode test");
}


void loop() {
  static uint8_t animation_mode = 1;
  static unsigned long s = millis();

  if (test_mode_update()) return;

  crsf.update();
  telemetry_update(crsf);

  if (crsf.isLinkUp()) {
    mecanum_update(
      crsf.getChannel(ROLL_CHANNEL),
      crsf.getChannel(PITCH_CHANNEL),
      crsf.getChannel(YAW_CHANNEL),
      crsf.getChannel(ARM_CHANNEL) > 1700
    );
  }
  else mecanum_failsafe();
  leds_animation(crsf.isLinkUp(), animation_mode);

  if (millis() - s >= 5000) {
    s = millis();
    Serial.printf("Battery voltage: %.2f V\n", battery_voltage());
    animation_mode++;
    if (animation_mode > 3) animation_mode = 1;
  }
}
