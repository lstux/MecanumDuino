#include "pins_config.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

#include <FastLED.h>
#include "leds.h"

#include "mecanum_wheels.h"
#include "servos.h"

//#include <ESP32Servo.h>

#define ROLL_CHANNEL     1
#define PITCH_CHANNEL    2
#define THROTTLE_CHANNEL 3
#define YAW_CHANNEL      4
#define ARM_CHANNEL      5

HardwareSerial SerialCRSF(1);
#ifdef USE_ALFREDO_CRSF
#include <AlfredoCRSF.h>
AlfredoCRSF crsf;
#else
#include <CRSFforArduino.hpp>
CRSFforArduino *crsf = nullptr;
#endif

HardwareSerial SerialVTX(2);

#ifndef USE_ALFREDO_CRSF
void crsfReceiveChannels(serialReceiverLayer::rcChannels_t *rcChannels) {
  static unsigned long lastPrint = millis();
    if (millis() - lastPrint >= 100)
    {
        lastPrint = millis();

        static bool initialised = false;
        static bool lastFailSafe = false;
        if (rcChannels->failsafe != lastFailSafe || !initialised)
        {
            initialised = true;
            lastFailSafe = rcChannels->failsafe;
            Serial.print("FailSafe: ");
            Serial.println(lastFailSafe ? "Active" : "Inactive");
        }

        if (rcChannels->failsafe == false)
        {
            Serial.print("RC Channels <A: ");
            Serial.print(crsf->rcToUs(rcChannels->value[0]));
            Serial.print(", E: ");
            Serial.print(crsf->rcToUs(rcChannels->value[1]));
            Serial.print(", T: ");
            Serial.print(crsf->rcToUs(rcChannels->value[2]));
            Serial.print(", R: ");
            Serial.print(crsf->rcToUs(rcChannels->value[3]));
            Serial.print(", Aux1: ");
            Serial.print(crsf->rcToUs(rcChannels->value[4]));
            Serial.print(", Aux2: ");
            Serial.print(crsf->rcToUs(rcChannels->value[5]));
            Serial.print(", Aux3: ");
            Serial.print(crsf->rcToUs(rcChannels->value[6]));
            Serial.print(", Aux4: ");
            Serial.print(crsf->rcToUs(rcChannels->value[7]));
            Serial.println(">");
        }
    }
}
#endif

float readBatteryVoltage() {
  return ((float)analogRead(BATTERY_PIN) / 4095.0) * 3.3 * BATTERY_COEFFICIENT;
}

void setup() {
  // En premier : mettre les ponts en H a l'arret avant tout delai d'init
  mecanum_begin();

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  Serial.begin(MONITOR_BAUDRATE);
  Serial.println("Setup started");

  Serial.printf("PCA9685 (0x%02X): %s\n", PCA9685_ADDR, servos_begin() ? "OK" : "absent");

  pinMode(BATTERY_PIN, INPUT);
  Serial.printf("Battery voltage: %.2f V\n", readBatteryVoltage());

  leds_begin();
  leds_fill(255, 63, 20);
  delay(200);

#ifdef USE_ALFREDO_CRSF
  SerialCRSF.begin(CRSF_BAUDRATE, SERIAL_8N1, UART1_RX_PIN, UART1_TX_PIN);
  if (!SerialCRSF) while (1) Serial.println("Invalid crsfSerial configuration");
  crsf.begin(SerialCRSF);
#else
  crsf = new CRSFforArduino(&SerialCRSF, UART1_RX_PIN, UART1_TX_PIN);
  if (!crsf->begin()) {
    Serial.println("CRSF init failed");
    while (1);
  }
  crsf->setRcChannelsCallback(crsfReceiveChannels);
#endif
  leds_fill(127, 127, 20);
  delay(200);

  SerialVTX.begin(VTX_BAUDRATE, SERIAL_8N1, UART2_RX_PIN, UART2_TX_PIN);
  leds_fill(63, 192, 127);
  delay(200);

  leds_fill(0, 255, 20);
  delay(200);

  Serial.println("Setup completed");
}


void loop() {
  static uint8_t animation_mode = 1;
  static unsigned long s = millis();
#ifdef USE_ALFREDO_CRSF
  crsf.update();
#else
  crsf->update();
#endif

#ifdef USE_ALFREDO_CRSF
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
#endif

  if (millis() - s >= 5000) {
    s = millis();
    Serial.printf("Battery voltage: %.2f V\n", readBatteryVoltage());
    animation_mode++;
    if (animation_mode > 3) animation_mode = 1;
  }
}
