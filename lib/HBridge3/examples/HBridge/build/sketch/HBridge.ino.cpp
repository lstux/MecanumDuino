#include <Arduino.h>
#line 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino"
#include "HBridge.h"

//PWM PINS : 3 5 6 9 10 11
#define I1_PIN 2
#define I2_PIN 4
#define E_PIN  3

HBridge *bridge;

#line 10 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino"
void setup();
#line 16 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino"
void loop();
#line 10 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino"
void setup() {
  Serial.begin(115200);
  bridge = new HBridge(I1_PIN, I2_PIN, E_PIN);
  bridge->begin();
}

void loop() {
  Serial.println("In loop");
  bridge->demo();
}

