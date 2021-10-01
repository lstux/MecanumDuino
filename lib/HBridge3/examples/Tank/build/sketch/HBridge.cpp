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

HBridge::HBridge(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin) {
  this->setPins(i1_pin, i2_pin, e_pin);
}

void HBridge::setPins(uint8_t i1_pin, uint8_t i2_pin, uint8_t e_pin) {
  this->pins[0] = i1_pin;
  this->pins[1] = i2_pin;
  this->pins[2] = e_pin;
}

uint8_t HBridge::motorIsSet() {
  return ((this->pins[0]!=0) && (this->pins[1]!=0) && (this->pins[2]!=0));
}

uint8_t HBridge::begin() {
  if (!this->motorIsSet()) return 0;
#ifdef DEBUG
  Serial.print("HBridge : initializing motor");
  Serial.print(", I1pin="); Serial.print(this->pins[0]);
  Serial.print(", I2pin="); Serial.print(this->pins[1]);
  Serial.print(", Epin="); Serial.println(this->pins[2]);
#endif
  pinMode(this->pins[0], OUTPUT);
  pinMode(this->pins[1], OUTPUT);
  pinMode(this->pins[2], OUTPUT);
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
  if (speed < 0) { digitalWrite(this->pins[0], 0); digitalWrite(this->pins[1], 1); speed = -speed; }
  else           { digitalWrite(this->pins[0], 1); digitalWrite(this->pins[1], 0); }
  if (speed > 255) return this->dbg("Bad speed value", 0);
  analogWrite(this->pins[2], speed); //E_pin
  return 1;
}

uint8_t HBridge::brake() {
  digitalWrite(this->pins[0], 0);
  digitalWrite(this->pins[1], 0);
  analogWrite(this->pins[2], 0);
  return 1;
}
