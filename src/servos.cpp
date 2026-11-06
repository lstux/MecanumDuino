#include "servos.h"
#include <Wire.h>

// Registres PCA9685
#define PCA_MODE1     0x00
#define PCA_MODE2     0x01
#define PCA_LED0_ON_L 0x06
#define PCA_PRESCALE  0xFE

#define PCA_MODE1_SLEEP 0x10
#define PCA_MODE1_AI    0x20
#define PCA_MODE1_RESTART 0x80
#define PCA_MODE2_OUTDRV 0x04

static bool present = false;
static uint16_t limit_min[SERVO_COUNT];
static uint16_t limit_max[SERVO_COUNT];

static bool pca_write(uint8_t reg, const uint8_t *data, uint8_t len) {
  Wire.beginTransmission(PCA9685_ADDR);
  Wire.write(reg);
  Wire.write(data, len);
  return Wire.endTransmission() == 0;
}

static bool pca_write8(uint8_t reg, uint8_t value) {
  return pca_write(reg, &value, 1);
}

bool servos_begin() {
  for (uint8_t i = 0; i < SERVO_COUNT; i++) {
    limit_min[i] = SERVO_DEFAULT_MIN_US;
    limit_max[i] = SERVO_DEFAULT_MAX_US;
  }

  Wire.beginTransmission(PCA9685_ADDR);
  present = Wire.endTransmission() == 0;
  if (!present) return false;

  // prescale = round(osc / (4096 * freq)) - 1, a regler en veille
  uint8_t prescale = (uint8_t)(PCA9685_OSC_HZ / (4096.0f * SERVO_FREQ_HZ) + 0.5f) - 1;
  pca_write8(PCA_MODE1, PCA_MODE1_SLEEP);
  pca_write8(PCA_PRESCALE, prescale);
  pca_write8(PCA_MODE2, PCA_MODE2_OUTDRV);
  pca_write8(PCA_MODE1, PCA_MODE1_AI);
  delay(5);
  pca_write8(PCA_MODE1, PCA_MODE1_AI | PCA_MODE1_RESTART);

  servos_release_all();
  return true;
}

bool servos_present() { return present; }

static void set_channel(uint8_t servo, uint16_t on, uint16_t off) {
  uint8_t buf[4] = { (uint8_t)on, (uint8_t)(on >> 8), (uint8_t)off, (uint8_t)(off >> 8) };
  pca_write(PCA_LED0_ON_L + 4 * servo, buf, 4);
}

void servo_write_us(uint8_t servo, uint16_t us) {
  if (!present || servo >= SERVO_COUNT) return;
  us = constrain(us, limit_min[servo], limit_max[servo]);
  // periode = 1e6 / freq microsecondes sur 4096 pas
  uint16_t ticks = (uint16_t)((uint32_t)us * 4096UL * SERVO_FREQ_HZ / 1000000UL);
  set_channel(servo, 0, ticks);
}

void servo_write_angle(uint8_t servo, float degrees) {
  if (servo >= SERVO_COUNT) return;
  degrees = constrain(degrees, 0.0f, 180.0f);
  servo_write_us(servo, limit_min[servo] + (uint16_t)((limit_max[servo] - limit_min[servo]) * degrees / 180.0f));
}

void servo_set_limits(uint8_t servo, uint16_t min_us, uint16_t max_us) {
  if (servo >= SERVO_COUNT || min_us >= max_us) return;
  limit_min[servo] = min_us;
  limit_max[servo] = max_us;
}

void servo_release(uint8_t servo) {
  if (!present || servo >= SERVO_COUNT) return;
  set_channel(servo, 0, 0x1000); // bit "full off" : sortie a 0, pas d'impulsion
}

void servos_release_all() {
  for (uint8_t i = 0; i < SERVO_COUNT; i++) servo_release(i);
}
