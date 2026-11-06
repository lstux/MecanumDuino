#include <Arduino.h>
#include <ESPDCMotor.h>
#include "mecanum_wheels.h"
#include "pins_config.h"
#include "config.h"

ESPDCMotor m1(MOTOR1_IN1_PIN, MOTOR1_IN2_PIN, MOTOR1_ISET_PIN, ESPDCMOTOR_INVERTED);
ESPDCMotor m2(MOTOR2_IN1_PIN, MOTOR2_IN2_PIN, MOTOR2_ISET_PIN, ESPDCMOTOR_INVERTED);
ESPDCMotor m3(MOTOR3_IN1_PIN, MOTOR3_IN2_PIN, MOTOR3_ISET_PIN);
ESPDCMotor m4(MOTOR4_IN1_PIN, MOTOR4_IN2_PIN, MOTOR4_ISET_PIN);
volatile long m1count = 0;
volatile long m2count = 0;
volatile long m3count = 0;
volatile long m4count = 0;

void IRAM_ATTR m1InterruptHandler() { if (!digitalRead(MOTOR1_CHB_PIN)) m1count++; else m1count--; Serial.println("M1 Interrupt"); }
void IRAM_ATTR m2InterruptHandler() { if (!digitalRead(MOTOR2_CHB_PIN)) m2count++; else m2count--; Serial.println("M2 Interrupt"); }
void IRAM_ATTR m3InterruptHandler() { if (!digitalRead(MOTOR3_CHB_PIN)) m3count++; else m3count--; Serial.println("M3 Interrupt"); }
void IRAM_ATTR m4InterruptHandler() { if (!digitalRead(MOTOR4_CHB_PIN)) m4count++; else m4count--; Serial.println("M4 Interrupt"); }

void mecanum_begin() {
  m1.begin(); pinMode(MOTOR1_CHA_PIN, INPUT_PULLUP); pinMode(MOTOR1_CHB_PIN, INPUT_PULLUP); attachInterrupt(MOTOR1_CHA_PIN, m1InterruptHandler, CHANGE);
  m2.begin(); pinMode(MOTOR1_CHA_PIN, INPUT_PULLUP); pinMode(MOTOR1_CHB_PIN, INPUT_PULLUP); attachInterrupt(MOTOR2_CHA_PIN, m2InterruptHandler, CHANGE);
  m3.begin(); pinMode(MOTOR1_CHA_PIN, INPUT_PULLUP); pinMode(MOTOR1_CHB_PIN, INPUT_PULLUP); attachInterrupt(MOTOR3_CHA_PIN, m3InterruptHandler, RISING);
  m4.begin(); pinMode(MOTOR1_CHA_PIN, INPUT_PULLUP); pinMode(MOTOR1_CHB_PIN, INPUT_PULLUP); attachInterrupt(MOTOR4_CHA_PIN, m4InterruptHandler, RISING);
}

void mecanum_failsafe() {
  m1.stop();
  m2.stop();
  m3.stop();
  m4.stop();
}

void mecanum_update(int roll, int pitch, int yaw, bool armed) {
  if (!armed) {
    mecanum_failsafe();
    return;
  }
  static unsigned long lastUpdate = 0;
  static long lm1count = 0, lm2count = 0, lm3count = 0, lm4count = 0;
  float sr1 = 0, sr2 = 0, sr3 = 0, sr4 = 0;
  if (m1.hasEncoder()) { sr1 = (float)(m1count - lm1count)/(millis() - lastUpdate); lm1count = m1count; }
  if (m2.hasEncoder()) { sr2 = (float)(m2count - lm2count)/(millis() - lastUpdate); lm2count = m2count; }
  if (m3.hasEncoder()) { sr3 = (float)(m3count - lm3count)/(millis() - lastUpdate); lm3count = m3count; }
  if (m4.hasEncoder()) { sr4 = (float)(m4count - lm4count)/(millis() - lastUpdate); lm4count = m4count; }
  lastUpdate = millis();

  if (yaw>1450 && yaw<1550) yaw = 1500;         float rot = (((float)yaw - 1500.0) / 500.0) * -1.0;
  if (roll>1450 && roll < 1550) roll = 1500;    float dx  = (((float)roll - 1500.0) / 500.0) * -1.0;
  if (pitch>1450 && pitch < 1550) pitch = 1500; float dy  = (((float)pitch - 1500.0) / 500.0) * 1.0;

  float mod = sqrt(dx*dx + dy*dy);
  if (mod > 1.0) mod = 1.0;
  float angle = atan2(dy, dx);

  float fwd = mod * sin(angle);
  float str = mod * cos(angle);
  float s1 = fwd + str - rot;
  float s2 = fwd - str - rot;
  float s3 = fwd + str + rot;
  float s4 = fwd - str + rot;
  float maxs = max(max(abs(s1), abs(s2)), max(abs(s3), abs(s4)));
  if (maxs > 1.0) {
    s1 /= maxs;
    s2 /= maxs;
    s3 /= maxs;
    s4 /= maxs;
  }

  m1.setSpeed(s1 * MOTOR_MAXSPEED);
  m2.setSpeed(s2 * MOTOR_MAXSPEED);
  m3.setSpeed(s3 * MOTOR_MAXSPEED);
  m4.setSpeed(s4 * MOTOR_MAXSPEED);

  // Debug output
  //Serial.printf("M1:%02.2f(%ld) M2:%02.2f(%ld) M3:%02.2f(%ld) M4:%02.2f(%ld)\n", s1, m1count, s2, m2count, s3, m3count, s4, m4count);
}
