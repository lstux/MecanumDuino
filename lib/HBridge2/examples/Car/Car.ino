#include "Car.h"

#define M_PIN 2
#define E_PIN 3
#define SERVO_PIN 6

Car *car;

void setup() {
  Serial.begin(115200);
  car = new Car(M_PIN, E_PIN, SERVO_PIN);
  car->begin();
}

void loop() {
  Serial.println("In loop");
  car->demo();
}
