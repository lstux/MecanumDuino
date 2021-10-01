#ifndef _Mecanum_h_
#define _Mecanum_h_

#include "HBridge.h"

#define FRONT 0
#define DIAGONAL 1
#define SIDE 2

class Mecanum {
  private:
    HBridge *motors[4];
  public:
    Mecanum();
    Mecanum(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin, uint8_t i5_pin, uint8_t i6_pin, uint8_t e3_pin, uint8_t i7_pin, uint8_t i8_pin, uint8_t e4_pin);
    void setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin, uint8_t i5_pin, uint8_t i6_pin, uint8_t e3_pin, uint8_t i7_pin, uint8_t i8_pin, uint8_t e4_pin);
    void setMotorPins(uint8_t motor, uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin);
    uint8_t begin();
    void demo();
    uint8_t setSpeed(int motor, int speed);
    uint8_t setSpeeds(int m1_speed, int m2_speed, int m3_speed, int m4_speed);
    uint8_t translate(int speed, uint8_t direction);
    uint8_t rotate(int speed);
    uint8_t drive(int speed, int direction, int rotation);
};

#endif
