#pragma once
#include <Arduino.h>

#define ESPDCMOTOR_UNINVERTED 0
#define ESPDCMOTOR_INVERTED   1

class ESPDCMotor {
  public:
    ESPDCMotor(int ch1pin, int ch2pin, int enpin, uint8_t inverted = ESPDCMOTOR_UNINVERTED, int encApin = -1, int encBpin = -1);
    void begin();
    void setDirection(uint8_t inverted);
    void setSpeed(int speed); // speed: -255 to 255
    void stop();
    long getCount() { return this->_encoderCount; }
    void updateCount(uint8_t dir) { if (dir>0) this->_encoderCount++; else this->_encoderCount--; }
    bool isInverted() { return this->_inverted == ESPDCMOTOR_INVERTED; }
    bool hasEncoder() { return this->_encA != -1 && this->_encB != -1; }

  private:
    int     _ch1pin;
    int     _ch2pin;
    int     _enpin;
    uint8_t _inverted;
    int     _encA;
    int     _encB;
    volatile long _encoderCount;
};
