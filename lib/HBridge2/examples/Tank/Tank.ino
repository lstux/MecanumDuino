#include "Tank.h"

#define M1_PIN 2
#define E1_PIN 3

#define M2_PIN 4
#define E2_PIN 5

Tank *tank;

void setup() {
  Serial.begin(115200);
  tank = new Tank(M1_PIN, E1_PIN, M2_PIN, E2_PIN);
  tank->begin();
}

void loop() {
  Serial.println("In loop");
  tank->demo();
}
