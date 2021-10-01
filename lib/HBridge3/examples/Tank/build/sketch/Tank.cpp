#include "Tank.h"

Tank::Tank() {
  this->motors[0] = new HBridge();
  this->motors[1] = new HBridge();
}

Tank::Tank(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin) {
  this->motors[0] = new HBridge(i1_pin, i2_pin, e1_pin);
  this->motors[1] = new HBridge(i3_pin, i4_pin, e2_pin);
}

void Tank::setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin) {
  this->motors[0]->setPins(i1_pin, i2_pin, e1_pin);
  this->motors[1]->setPins(i3_pin, i4_pin, e2_pin);
}

uint8_t Tank::begin() {
  uint8_t e=0;
  e += this->motors[0]->begin();
  e += this->motors[0]->begin();
}

void Tank::demo() {
  return;
}

uint8_t Tank::setSpeed(int motor, int speed) {
  return this->motors[motor]->setSpeed(speed);
}

uint8_t Tank::setSpeeds(int m1_speed, int m2_speed) {
  uint8_t e=0;
  e += this->motors[0]->setSpeed(m1_speed);
  e += this->motors[1]->setSpeed(m2_speed);
  return e;
}
