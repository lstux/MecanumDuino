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
#include "control.h"
#include "wifi_manager.h"
#include "lidar.h"
#include "espnow_rx.h"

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

  // Lidar (UART0) avant l'ELRS : le TX de l'UART0 est sur 43 au demarrage (messages de boot) ;
  // en configurant l'UART1 ensuite, c'est bien lui qui garde la broche 43.
  lidar_begin();
  SerialCRSF.begin(CRSF_BAUDRATE, SERIAL_8N1, UART1_RX_PIN, UART1_TX_PIN);
  if (!SerialCRSF) while (1) Serial.println("Invalid crsfSerial configuration");
  crsf.begin(SerialCRSF);
  espnow_begin();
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
  static bool radio_seen = false;

  // Wi-Fi (web) seulement si aucune radio ne s'est connectee peu apres le demarrage :
  // en client, il ferait changer de canal et couperait ESP-NOW
  if (crsf.isLinkUp() || espnow_link_up()) radio_seen = true;
  if (!radio_seen && !wifi_started() && millis() > WIFI_RADIO_WAIT_MS) wifi_start();

  lidar_update();
  if (test_mode_update()) return;

  crsf.update();
  telemetry_update(crsf);
  control_update(crsf);
  espnow_update(control_armed());
  leds_animation(crsf.isLinkUp() || espnow_link_up(), animation_mode);

  if (millis() - s >= 5000) {
    s = millis();
    Serial.printf("Battery voltage: %.2f V\n", battery_voltage());
    animation_mode++;
    if (animation_mode > 3) animation_mode = 1;
  }
}
