#ifndef _Car_h_
#define _Car_h_

#include "HBridge.h"
#include <Servo.h>

class Car {
  private:
    HBridge *motor;
    Servo   *servo;
  public:
    Car();
    Car(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin, uint8_t servo_pin);
    void setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin, uint8_t servo_pin);
    uint8_t begin();
    void demo();
    uint8_t setSpeed(int speed);
    uint8_t setDirection(int direction);
    uint8_t drive(int speed, int direction);
};

#endif
