#include "control.h"
#include "config.h"
#include "mecanum_wheels.h"
#include "servos.h"

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static volatile ControlSource source = CONTROL_NONE;
static volatile bool elrs_link = false;
static volatile bool elrs_armed = false;
static volatile bool locked = false;

// Etat web, protege par mux (ecrit par la tache du serveur web, lu par loop)
static bool web_armed = false;
static float web_roll = 0, web_pitch = 0, web_yaw = 0;
static unsigned long web_last = 0;
static int16_t servo_pending[16];
static uint16_t servo_dirty = 0;

bool control_web_arm(bool on) {
  if (on && (elrs_link || locked)) return false;
  portENTER_CRITICAL(&mux);
  web_armed = on;
  web_roll = web_pitch = web_yaw = 0;
  web_last = millis();
  portEXIT_CRITICAL(&mux);
  return true;
}

void control_web_disarm() { control_web_arm(false); }

bool control_web_drive(float roll, float pitch, float yaw) {
  if (elrs_link || locked) return false;
  portENTER_CRITICAL(&mux);
  bool ok = web_armed;
  if (ok) {
    web_roll  = constrain(roll,  -1.0f, 1.0f);
    web_pitch = constrain(pitch, -1.0f, 1.0f);
    web_yaw   = constrain(yaw,   -1.0f, 1.0f);
    web_last  = millis();
  }
  portEXIT_CRITICAL(&mux);
  return ok;
}

bool control_web_servo(uint8_t ch, int us) {
  if (elrs_link || locked || ch > 15) return false;
  portENTER_CRITICAL(&mux);
  servo_pending[ch] = us;
  servo_dirty |= 1 << ch;
  portEXIT_CRITICAL(&mux);
  return true;
}

void control_lock(bool l) {
  locked = l;
  if (l) control_web_disarm();
}

void control_update(AlfredoCRSF &crsf) {
  elrs_link = crsf.isLinkUp();

  // Commandes servo en attente (I2C uniquement depuis loop)
  portENTER_CRITICAL(&mux);
  uint16_t dirty = servo_dirty;
  int16_t pending[16];
  memcpy(pending, servo_pending, sizeof(pending));
  servo_dirty = 0;
  portEXIT_CRITICAL(&mux);
  for (uint8_t ch = 0; ch < 16; ch++) {
    if (!(dirty & (1 << ch))) continue;
    if (pending[ch] > 0) servo_write_us(ch, pending[ch]);
    else servo_release(ch);
  }

  if (locked) {
    source = CONTROL_NONE;
    mecanum_failsafe();
    return;
  }

  if (elrs_link) {
    source = CONTROL_ELRS;
    control_web_disarm();
    elrs_armed = crsf.getChannel(CH_ARM) > CH_ARM_THRESHOLD;
    mecanum_update(crsf.getChannel(CH_ROLL), crsf.getChannel(CH_PITCH), crsf.getChannel(CH_YAW), elrs_armed);
    return;
  }
  elrs_armed = false;

  portENTER_CRITICAL(&mux);
  unsigned long age = millis() - web_last;
  if (web_armed && age > WEB_DISARM_MS) web_armed = false;
  bool armed = web_armed;
  float r = web_roll, p = web_pitch, y = web_yaw;
  portEXIT_CRITICAL(&mux);

  if (armed) {
    source = CONTROL_WEB;
    if (age < WEB_CMD_TIMEOUT_MS) mecanum_drive(r, p, y, true);
    else mecanum_failsafe();
  } else {
    source = CONTROL_NONE;
    mecanum_failsafe();
  }
}

ControlSource control_source() { return source; }

const char *control_source_name() {
  switch (source) {
    case CONTROL_ELRS: return "elrs";
    case CONTROL_WEB:  return "web";
    default:           return "none";
  }
}

bool control_armed() {
  if (source == CONTROL_ELRS) return elrs_armed;
  return web_armed;
}
