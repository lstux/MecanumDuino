#include "Mecanum.h"

Mecanum::Mecanum() {
  for (uint8_t i=0; i<4; i++) { this->motors[i] = new HBridge(); }
}

Mecanum::Mecanum(uint8_t m1_pin, uint8_t e1_pin, uint8_t m2_pin, uint8_t e2_pin, uint8_t m3_pin, uint8_t e3_pin, uint8_t m4_pin, uint8_t e4_pin) {
  this->motors[0] = new HBridge(m1_pin, e1_pin);
  this->motors[1] = new HBridge(m2_pin, e2_pin);
  this->motors[2] = new HBridge(m3_pin, e3_pin);
  this->motors[3] = new HBridge(m4_pin, e4_pin);
}

void Mecanum::setPins(uint8_t m1_pin, uint8_t e1_pin, uint8_t m2_pin, uint8_t e2_pin, uint8_t m3_pin, uint8_t e3_pin, uint8_t m4_pin, uint8_t e4_pin) {
  this->motors[0]->setPins(m1_pin, e1_pin);
  this->motors[1]->setPins(m2_pin, e2_pin);
  this->motors[2]->setPins(m3_pin, e3_pin);
  this->motors[3]->setPins(m4_pin, e4_pin);
}

uint8_t Mecanum::begin() {
  uint8_t e=0;
  for (uint8_t i=0; i<4; i++) { e += this->motors[i]->begin(); }
  return e;
}

void Mecanum::demo() {
  return;
}

uint8_t Mecanum::setSpeed(int motor, int speed) {
  return this->motors[motor]->setSpeed(speed);
}

uint8_t Mecanum::setSpeeds(int m1_speed, int m2_speed, int m3_speed, int m4_speed) {
  uint8_t e=0;
  e += this->motors[0]->setSpeed(m1_speed);
  e += this->motors[1]->setSpeed(m2_speed);
  e += this->motors[2]->setSpeed(m3_speed);
  e += this->motors[3]->setSpeed(m4_speed);
  return e;
}

uint8_t Mecanum::translate(int speed, uint8_t direction) {
  switch(direction) {
    case FRONT: return this->setSpeeds(speed, speed, speed, speed); break;
    case DIAGONAL: if (speed>0) return this->setSpeeds(speed, 0, 0, speed); else return this->setSpeeds(0,speed, speed, 0); break;
    case SIDE: return this->setSpeeds(speed, -speed, -speed, speed); break;
  }
  return 0
}

uint8_t Mecanum::rotate(int speed) {
  return this->setSpeeds(speed, -speed, speed, -speed);
}

uint8_t Mecanum::drive(int speed, int direction, int rotation=0) {
  uint8_t e=0;
  return e;
}
