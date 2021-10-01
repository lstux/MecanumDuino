#include <Arduino.h>
#line 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino"
#include "Car.h"

//PWM PINS : 3 5 6 9 10 11
#define I1_PIN 2
#define I2_PIN 4
#define E_PIN  3
#define SERVO_PIN 5

Car *car;

#line 11 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino"
void setup();
#line 17 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino"
void loop();
#line 11 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino"
void setup() {
  Serial.begin(115200);
  car = new Car(I1_PIN, I2_PIN, E_PIN, SERVO_PIN);
  car->begin();
}

void loop() {
  Serial.println("In loop");
  car->demo();
}

