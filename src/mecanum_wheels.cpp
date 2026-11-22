#include <Arduino.h>
#include <ESPDCMotor.h>
#include "mecanum_wheels.h"
#include "pins_config.h"
#include "config.h"

// Sens repris de la V1 : a verifier en mode test (« motor n v ») apres recablage
ESPDCMotor m1(MOTOR1_IN1_PIN, MOTOR1_IN2_PIN, ESPDCMOTOR_INVERTED, MOTOR1_CHA_PIN, MOTOR1_CHB_PIN);
ESPDCMotor m2(MOTOR2_IN1_PIN, MOTOR2_IN2_PIN, ESPDCMOTOR_INVERTED, MOTOR2_CHA_PIN, MOTOR2_CHB_PIN);
ESPDCMotor m3(MOTOR3_IN1_PIN, MOTOR3_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR3_CHA_PIN, MOTOR3_CHB_PIN);
ESPDCMotor m4(MOTOR4_IN1_PIN, MOTOR4_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR4_CHA_PIN, MOTOR4_CHB_PIN);
volatile long m1count = 0;
volatile long m2count = 0;
volatile long m3count = 0;
volatile long m4count = 0;

void IRAM_ATTR m1InterruptHandler() { if (!digitalRead(MOTOR1_CHB_PIN)) m1count++; else m1count--; }
void IRAM_ATTR m2InterruptHandler() { if (!digitalRead(MOTOR2_CHB_PIN)) m2count++; else m2count--; }
void IRAM_ATTR m3InterruptHandler() { if (!digitalRead(MOTOR3_CHB_PIN)) m3count++; else m3count--; }
void IRAM_ATTR m4InterruptHandler() { if (!digitalRead(MOTOR4_CHB_PIN)) m4count++; else m4count--; }

void mecanum_begin() {
  m1.begin(); attachInterrupt(MOTOR1_CHA_PIN, m1InterruptHandler, CHANGE);
  m2.begin(); attachInterrupt(MOTOR2_CHA_PIN, m2InterruptHandler, CHANGE);
  m3.begin(); attachInterrupt(MOTOR3_CHA_PIN, m3InterruptHandler, RISING);
  m4.begin(); attachInterrupt(MOTOR4_CHA_PIN, m4InterruptHandler, RISING);
}

void mecanum_motor(uint8_t n, int speed) {
  ESPDCMotor *motors[4] = { &m1, &m2, &m3, &m4 };
  if (n < 1 || n > 4) return;
  motors[n - 1]->setSpeed(speed);
}

void mecanum_counts(long counts[4]) {
  noInterrupts();
  counts[0] = m1count; counts[1] = m2count; counts[2] = m3count; counts[3] = m4count;
  interrupts();
}

void mecanum_reset_counts() {
  noInterrupts();
  m1count = m2count = m3count = m4count = 0;
  interrupts();
}

void mecanum_failsafe() {
  m1.stop();
  m2.stop();
  m3.stop();
  m4.stop();
}

// Valeur de voie RC (1000..2000 us) -> -1..1, avec zone morte au centre
static float stick(int us) {
  if (us > 1450 && us < 1550) return 0;
  return constrain((us - 1500) / 500.0f, -1.0f, 1.0f);
}

void mecanum_update(int roll, int pitch, int yaw, bool armed) {
  mecanum_drive(stick(roll), stick(pitch), stick(yaw), armed);
}

void mecanum_drive(float roll, float pitch, float yaw, bool armed) {
  if (!armed) {
    mecanum_failsafe();
    return;
  }
  static unsigned long lastUpdate = 0;
  static long lm1count = 0, lm2count = 0, lm3count = 0, lm4count = 0;
  float sr1 = 0, sr2 = 0, sr3 = 0, sr4 = 0;
  if (millis() == lastUpdate) return; // au plus une mise a jour par ms (evite la division par 0)
  if (m1.hasEncoder()) { sr1 = (float)(m1count - lm1count)/(millis() - lastUpdate); lm1count = m1count; }
  if (m2.hasEncoder()) { sr2 = (float)(m2count - lm2count)/(millis() - lastUpdate); lm2count = m2count; }
  if (m3.hasEncoder()) { sr3 = (float)(m3count - lm3count)/(millis() - lastUpdate); lm3count = m3count; }
  if (m4.hasEncoder()) { sr4 = (float)(m4count - lm4count)/(millis() - lastUpdate); lm4count = m4count; }
  lastUpdate = millis();

  float rot = -yaw;
  float dx  = roll;
  float dy  = pitch;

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
