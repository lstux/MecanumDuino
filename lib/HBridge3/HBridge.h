#ifndef _HBRIDGE_H_
#define _HBRIDGE_H_
//https://passionelectronique.fr/tutoriel-l298n/

#define DEBUG

#include <Arduino.h>
#include <stdint.h>

class HBridge {
  private:
    uint8_t pins[3] = {0,0,0};
    void setMotorPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin);
    uint8_t motorIsSet();
  public:
    HBridge();
    HBridge(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin);
    uint8_t dbg(const char* msg, uint8_t e);
    void setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin);
    uint8_t begin();
    void demo();
    uint8_t setSpeed(int speed);
    uint8_t brake();
};

#endif
