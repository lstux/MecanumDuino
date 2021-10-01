#include "HBridge.h"

uint8_t HBridge::dbg(const char* msg, uint8_t e) {
#ifdef DEBUG
  Serial.print("HBridge debug : ");
  Serial.println(msg);
#endif
  return e;
}

HBridge::HBridge() {
  return;
}

HBridge::HBridge(uint8_t m_pin, uint8_t e_pin) {
  this->setPins(m_pin, e_pin);
}

void HBridge::setPins(uint8_t m_pin, uint8_t e_pin) {
  this->pins[0] = m_pin;
  this->pins[1] = e_pin;
}

uint8_t HBridge::motorIsSet() {
  if ((this->pins[0]==0) || (this->pins[1]==0)) return 0;
  return 1;
}

uint8_t HBridge::begin() {
  if (!this->motorIsSet()) return 0;
#ifdef DEBUG
  Serial.print("HBridge : initializing motor");
  Serial.print(", Mpin="); Serial.print(this->pins[0]);
  Serial.print(", Epin="); Serial.println(this->pins[1]);
#endif
  pinMode(this->pins[0], OUTPUT);
  pinMode(this->pins[1], OUTPUT);
  return 1;
}

void HBridge::demo() {
  int s;
  this->dbg("Running motor forward, accelerating up to half speed", 0);
  for (s=0; s<=127; s++) { this->setSpeed(s); delay(10); }
  delay(200);
  this->dbg("Accelerating to full speed", 0);
  for (s=130; s<255; s++) { this->setSpeed(s); delay(10); }
  delay(200);
  this->dbg("Decelerating to stop", 0);
  for (s=254; s>=0; s--) { this->setSpeed(s); delay(10); }
  delay(200);
  this->dbg("Running motor backward, accelerating up to half speed", 0);
  for (s=0; s<=127; s++) { this->setSpeed(-s); delay(10); }
  delay(200);
  this->dbg("Accelerating to full speed", 0);
  for (s=130; s<255; s++) { this->setSpeed(-s); delay(10); }
  delay(200);
  this->dbg("Decelerating to stop", 0);
  for (s=254; s>=0; s--) { this->setSpeed(-s); delay(10); }
  delay(200);
}

uint8_t HBridge::setSpeed(int speed) {
#ifdef DEBUG
  Serial.print("HBridge::setSpeed(speed="); Serial.print(speed); Serial.println(");");
#endif
  uint8_t dir = 0;
  if (speed < 0) { dir = 1; speed = -speed; }
  if (speed > 255) return this->dbg("Bad speed value", 0);
  digitalWrite(this->pins[0], dir); //M_pin
  analogWrite(this->pins[1], speed); //E_pin
  return 1;
}
