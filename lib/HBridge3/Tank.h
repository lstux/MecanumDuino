#ifndef _Tank_h_
#define _Tank_h_

#include "HBridge.h"

class Tank {
  private:
    HBridge *motors[2];
  public:
    Tank();
    Tank(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin);
    void setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e1_pin, uint8_t i3_pin, uint8_t i4_pin, uint8_t e2_pin);
    uint8_t begin();
    void demo();
    uint8_t setSpeed(int motor, int speed);
    uint8_t setSpeeds(int m1_speed, int m2_speed);
};

#endif
