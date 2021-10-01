#include <Arduino.h>
#line 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
#include "Mecanum.h"

//PWM PINS : 3 5 6 9 10 11

#define I1_PIN 2
#define I2_PIN 4
#define E1_PIN 3

#define I3_PIN 5
#define I4_PIN 7
#define E2_PIN 6

#define I5_PIN 8
#define I6_PIN 10
#define E3_PIN 9

#define I7_PIN 12
#define I8_PIN 13
#define E4_PIN 11

Mecanum *mecanum;

#line 23 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
void setup();
#line 29 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
void loop();
#line 23 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
void setup() {
  Serial.begin(115200);
  mecanum = new Mecanum(I1_PIN, I2_PIN, E1_PIN, I3_PIN, I4_PIN, E2_PIN, I5_PIN, I6_PIN, E3_PIN, I7_PIN, I8_PIN, E4_PIN);
  mecanum->begin();
}

void loop() {
  Serial.println("In loop");
  mecanum->demo();
}

