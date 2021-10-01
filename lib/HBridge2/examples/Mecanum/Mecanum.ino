#include "Mecanum.h"

#define M1_PIN 2
#define E1_PIN 3

#define M2_PIN 4
#define E2_PIN 5

#define M3_PIN 6
#define E3_PIN 7

#define M4_PIN 8
#define E4_PIN 9

Mecanum *mecanum;

void setup() {
  Serial.begin(115200);
  mecanum = new Mecanum(M1_PIN, E1_PIN, M2_PIN, E2_PIN, M3_PIN, E3_PIN, M4_PIN, E4_PIN);
  mecanum->begin();
}

void loop() {
  Serial.println("In loop");
  mecanum->demo();
}
