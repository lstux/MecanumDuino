#include "Car.h"

Car::Car() {
  this->motor = new HBridge();
  this->servo = new Servo();
}

Car::Car(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin, uint8_t servo_pin) {
  this->motor = new HBridge(i1_pin, i2_pin, e_pin);
  this->servo = new Servo();
  this->servo->attach(servo_pin);
}

void Car::setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin, uint8_t servo_pin) {
  this->motor->setPins(i1_pin, i2_pin, e_pin);
  this->servo->attach(servo_pin);
}

uint8_t Car::begin() {
  this->servo->write(90);
  return this->motor->begin();
}

void Car::demo() {
  return;
}

uint8_t Car::setSpeed(int speed) {
  return this->motor->setSpeed(speed);
}

uint8_t Car::setDirection(int direction) {
  this->servo->write(direction);
  return 1;
}

uint8_t Car::drive(int speed, int direction) {
  uint8_t e=0;
  e += this->setSpeed(speed);
  e += this->setDirection(direction);
}
