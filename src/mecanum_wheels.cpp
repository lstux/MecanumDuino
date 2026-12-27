#include <Arduino.h>
#include <ESPDCMotor.h>
#include <Preferences.h>
#include "mecanum_wheels.h"
#include "pins_config.h"
#include "config.h"

// Sens appliques au demarrage d'apres la NVS (defauts : MOTOR_INVERT_DEFAULT dans config.h)
ESPDCMotor m1(MOTOR1_IN1_PIN, MOTOR1_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR1_CHA_PIN, MOTOR1_CHB_PIN);
ESPDCMotor m2(MOTOR2_IN1_PIN, MOTOR2_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR2_CHA_PIN, MOTOR2_CHB_PIN);
ESPDCMotor m3(MOTOR3_IN1_PIN, MOTOR3_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR3_CHA_PIN, MOTOR3_CHB_PIN);
ESPDCMotor m4(MOTOR4_IN1_PIN, MOTOR4_IN2_PIN, ESPDCMOTOR_UNINVERTED, MOTOR4_CHA_PIN, MOTOR4_CHB_PIN);
static ESPDCMotor *const motors[4] = { &m1, &m2, &m3, &m4 };
static uint8_t motor_inv = MOTOR_INVERT_DEFAULT;
static uint8_t enc_inv = ENCODER_INVERT_DEFAULT;
static volatile uint8_t test_n = 0;          // roue en essai (1..4), 0 = aucune
static volatile unsigned long test_until = 0;
volatile long m1count = 0;
volatile long m2count = 0;
volatile long m3count = 0;
volatile long m4count = 0;

void IRAM_ATTR m1InterruptHandler() { if (!digitalRead(MOTOR1_CHB_PIN)) m1count++; else m1count--; }
void IRAM_ATTR m2InterruptHandler() { if (!digitalRead(MOTOR2_CHB_PIN)) m2count++; else m2count--; }
void IRAM_ATTR m3InterruptHandler() { if (!digitalRead(MOTOR3_CHB_PIN)) m3count++; else m3count--; }
void IRAM_ATTR m4InterruptHandler() { if (!digitalRead(MOTOR4_CHB_PIN)) m4count++; else m4count--; }

static void apply_directions() {
  for (int i = 0; i < 4; i++) motors[i]->setDirection((motor_inv >> i) & 1 ? ESPDCMOTOR_INVERTED : ESPDCMOTOR_UNINVERTED);
}

void mecanum_begin() {
  Preferences p;
  if (p.begin("motors", true)) {
    motor_inv = p.getUChar("inv", MOTOR_INVERT_DEFAULT) & 0x0F;
    enc_inv = p.getUChar("enc", ENCODER_INVERT_DEFAULT) & 0x0F;
    p.end();
  }
  apply_directions();
  m1.begin(); attachInterrupt(MOTOR1_CHA_PIN, m1InterruptHandler, CHANGE);
  m2.begin(); attachInterrupt(MOTOR2_CHA_PIN, m2InterruptHandler, CHANGE);
  m3.begin(); attachInterrupt(MOTOR3_CHA_PIN, m3InterruptHandler, RISING);
  m4.begin(); attachInterrupt(MOTOR4_CHA_PIN, m4InterruptHandler, RISING);
}

void mecanum_motor(uint8_t n, int speed) {
  if (n < 1 || n > 4) return;
  motors[n - 1]->setSpeed(speed);
}

void mecanum_counts(long counts[4]) {
  noInterrupts();
  counts[0] = m1count; counts[1] = m2count; counts[2] = m3count; counts[3] = m4count;
  interrupts();
  for (int i = 0; i < 4; i++) if ((enc_inv >> i) & 1) counts[i] = -counts[i];
}

uint8_t mecanum_motor_inverted() { return motor_inv; }
uint8_t mecanum_encoder_inverted() { return enc_inv; }

void mecanum_set_inverted(uint8_t motors_mask, uint8_t enc_mask) {
  motor_inv = motors_mask & 0x0F;
  enc_inv = enc_mask & 0x0F;
  apply_directions();
  Preferences p;
  if (p.begin("motors", false)) {
    p.putUChar("inv", motor_inv);
    p.putUChar("enc", enc_inv);
    p.end();
  }
  Serial.printf("Sens : moteurs inverses 0x%X, encodeurs inverses 0x%X (enregistre)\n", motor_inv, enc_inv);
}

void mecanum_test_start(uint8_t n, int dir) {
  if (n < 1 || n > 4) return;
  mecanum_failsafe();
  test_until = millis() + MOTOR_TEST_MS;
  test_n = n;
  motors[n - 1]->setSpeed(dir < 0 ? -MOTOR_TEST_SPEED : MOTOR_TEST_SPEED);
}

bool mecanum_test_running() {
  if (test_n && (long)(millis() - test_until) >= 0) {
    motors[test_n - 1]->stop();
    test_n = 0;
  }
  return test_n != 0;
}

void mecanum_reset_counts() {
  noInterrupts();
  m1count = m2count = m3count = m4count = 0;
  interrupts();
}

void mecanum_failsafe() {
  test_n = 0;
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
  test_n = 0;  // une commande de conduite annule l'essai d'une roue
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
