#include <Arduino.h>
#line 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
#include "Tank.h"

//PWM PINS : 3 5 6 9 10 11
#define I1_PIN 2
#define I2_PIN 4
#define E1_PIN 3

#define I3_PIN 5
#define I4_PIN 7
#define E2_PIN 6

Tank *tank;

#line 14 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
void setup();
#line 20 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
void loop();
#line 14 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
void setup() {
  Serial.begin(115200);
  tank = new Tank(I1_PIN, I2_PIN, E1_PIN, I3_PIN, I4_PIN, E2_PIN);
  tank->begin();
}

void loop() {
  Serial.println("In loop");
  tank->demo();
}

