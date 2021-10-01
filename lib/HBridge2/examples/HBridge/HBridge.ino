#include "HBridge.h"

#define M_PIN 2
#define E_PIN 3

HBridge *bridge;

void setup() {
  Serial.begin(115200);
  bridge = new HBridge(M_PIN, E_PIN);
  bridge->begin();
}

void loop() {
  Serial.println("In loop");
  bridge->demo();
}
