#ifndef _DUALHBRIDGE_H_
#define _DUALHBRIDGE_H_

#define DEBUG

#include <Arduino.h>
#include <stdint.h>

class HBridge {
  private:
    uint8_t pins[2] = {0,0};
    void setMotorPins(uint8_t m_pin, uint8_t e_pin);
    uint8_t motorIsSet();
  public:
    HBridge();
    HBridge(uint8_t m_pin, uint8_t e_pin);
    uint8_t dbg(const char* msg, uint8_t e);
    void setPins(uint8_t m_pin, uint8_t e_pin);
    uint8_t begin();
    void demo();
    uint8_t setSpeed(int speed);
};

#endif
