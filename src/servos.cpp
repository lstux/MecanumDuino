#include "servos.h"
#include "pins_config.h"
#include <Wire.h>

// Servos 0..5 (bras) : PCA9685 en I2C. Servos camera (SERVO_CAM_PAN / SERVO_CAM_TILT) :
// GPIO directes (CAM_PAN_PIN / CAM_TILT_PIN) en LEDC 50 Hz, utilisables meme sans PCA9685.
#define CAM_LEDC_BITS 16
#define CAM_LEDC_CH_PAN  6   // canaux LEDC (cœur Arduino 2.x ; en 3.x l'allocation est automatique)
#define CAM_LEDC_CH_TILT 7

static bool is_cam(uint8_t servo) { return servo == SERVO_CAM_PAN || servo == SERVO_CAM_TILT; }
static int cam_pin(uint8_t servo) { return servo == SERVO_CAM_PAN ? CAM_PAN_PIN : CAM_TILT_PIN; }

static void cam_begin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(CAM_PAN_PIN, SERVO_FREQ_HZ, CAM_LEDC_BITS);
  ledcAttach(CAM_TILT_PIN, SERVO_FREQ_HZ, CAM_LEDC_BITS);
#else
  ledcSetup(CAM_LEDC_CH_PAN, SERVO_FREQ_HZ, CAM_LEDC_BITS);
  ledcSetup(CAM_LEDC_CH_TILT, SERVO_FREQ_HZ, CAM_LEDC_BITS);
  ledcAttachPin(CAM_PAN_PIN, CAM_LEDC_CH_PAN);
  ledcAttachPin(CAM_TILT_PIN, CAM_LEDC_CH_TILT);
#endif
}

// Impulsion en µs (0 = pas d'impulsion : servo non maintenu)
static void cam_write_us(uint8_t servo, uint16_t us) {
  uint32_t duty = (uint32_t)((uint64_t)us * ((1UL << CAM_LEDC_BITS) - 1) * SERVO_FREQ_HZ / 1000000UL);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(cam_pin(servo), duty);
#else
  ledcWrite(servo == SERVO_CAM_PAN ? CAM_LEDC_CH_PAN : CAM_LEDC_CH_TILT, duty);
#endif
}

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

  cam_begin();
  cam_write_us(SERVO_CAM_PAN, 0);
  cam_write_us(SERVO_CAM_TILT, 0);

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
  if (servo >= SERVO_COUNT) return;
  us = constrain(us, limit_min[servo], limit_max[servo]);
  if (is_cam(servo)) { cam_write_us(servo, us); return; }
  if (!present) return;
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
  if (servo >= SERVO_COUNT) return;
  if (is_cam(servo)) { cam_write_us(servo, 0); return; }
  if (!present) return;
  set_channel(servo, 0, 0x1000); // bit "full off" : sortie a 0, pas d'impulsion
}

void servos_release_all() {
  for (uint8_t i = 0; i < SERVO_COUNT; i++) servo_release(i);
}
