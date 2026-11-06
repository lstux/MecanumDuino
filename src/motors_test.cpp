#include <Arduino.h>
#include <ESPDCMotor.h>

#define TESTSPEED 10
extern ESPDCMotor m1, m2, m3, m4;

void forward(int speed) {
  m1.setSpeed(speed);
  m2.setSpeed(speed);
  m3.setSpeed(speed);
  m4.setSpeed(speed);
}

void backward(int speed) {
  m1.setSpeed(-speed);
  m2.setSpeed(-speed);
  m3.setSpeed(-speed);
  m4.setSpeed(-speed);
}

void left(int speed) {
  m1.setSpeed(-speed);
  m2.setSpeed(speed);
  m3.setSpeed(speed);
  m4.setSpeed(-speed);
}

void right(int speed) {
  m1.setSpeed(speed);
  m2.setSpeed(-speed);
  m3.setSpeed(-speed);
  m4.setSpeed(speed);
}

void stop() {
  m1.stop();
  m2.stop();
  m3.stop();
  m4.stop();
}

void motors_testloop() {
  Serial.println("Forward");
  forward(TESTSPEED);
  delay(2000);
  stop();
  delay(200);
  Serial.println("Backward");
  backward(TESTSPEED);
  delay(2000);
  stop();
  delay(200);
  Serial.println("Left");
  left(TESTSPEED);
  delay(2000);
  stop();
  delay(200);
  Serial.println("Right");
  right(TESTSPEED);
  delay(2000);
  stop();
  delay(200);
  Serial.println("Stop");
  stop();
  delay(1000);
}