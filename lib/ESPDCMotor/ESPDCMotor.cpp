#include "ESPDCMotor.h"

ESPDCMotor::ESPDCMotor(int ch1pin, int ch2pin, int enpin, uint8_t inverted) {
  this->_ch1pin = ch1pin;
  this->_ch2pin = ch2pin;
  this->_enpin  = enpin;
  this->_inverted = inverted;
}

void ESPDCMotor::begin() {
  pinMode(this->_ch1pin, OUTPUT);
  pinMode(this->_ch2pin, OUTPUT);
  pinMode(this->_enpin,  OUTPUT);
  this->stop();
}

void ESPDCMotor::setDirection(uint8_t inverted) {
  this->_inverted = inverted;
  return;
}

void ESPDCMotor::stop() {
  digitalWrite(this->_ch1pin, LOW);
  digitalWrite(this->_ch2pin, LOW);
  analogWrite(this->_enpin,   0);
  return;
}

void ESPDCMotor::setSpeed(int speed) {
  if (speed == 0) {
    this->stop();
    return;
  }
  speed = constrain(speed, -255, 255);
  if (this->_inverted) speed = speed * -1;
  // Forward
  if (speed >= 0) {
    digitalWrite(this->_ch1pin, HIGH);
    digitalWrite(this->_ch2pin, LOW);
  }
  else {
    digitalWrite(this->_ch1pin, LOW);
    digitalWrite(this->_ch2pin, HIGH);
  }
  analogWrite(this->_enpin, abs(speed));
  return;
}
