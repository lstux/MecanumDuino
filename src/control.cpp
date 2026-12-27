#include "control.h"
#include "config.h"
#include "mecanum_wheels.h"
#include "servos.h"
#include "espnow_rx.h"

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static volatile ControlSource source = CONTROL_NONE;
static volatile bool elrs_link = false;
static volatile bool espnow_link = false;
static volatile bool radio_armed = false;   // ELRS ou ESP-NOW, selon la source
static bool rearm_needed = false;
static volatile bool locked = false;

// Etat web, protege par mux (ecrit par la tache du serveur web, lu par loop)
static bool web_armed = false;
static float web_roll = 0, web_pitch = 0, web_yaw = 0;
static unsigned long web_last = 0;
static int16_t servo_pending[16];
static uint16_t servo_dirty = 0;

static const char *source_name(ControlSource s) {
  switch (s) {
    case CONTROL_ELRS:   return "elrs";
    case CONTROL_ESPNOW: return "espnow";
    case CONTROL_WEB:    return "web";
    default:             return "none";
  }
}

bool control_web_arm(bool on) {
  if (on && (locked || control_radio_active())) return false;
  portENTER_CRITICAL(&mux);
  web_armed = on;
  web_roll = web_pitch = web_yaw = 0;
  web_last = millis();
  portEXIT_CRITICAL(&mux);
  return true;
}

void control_web_disarm() { control_web_arm(false); }

bool control_web_drive(float roll, float pitch, float yaw) {
  if (locked || (source != CONTROL_WEB && source != CONTROL_NONE)) return false;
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
  if (locked || ch > 15 || (source != CONTROL_WEB && source != CONTROL_NONE)) return false;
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

// Arbitrage : voir control.h
void control_update(AlfredoCRSF &crsf) {
  elrs_link = crsf.isLinkUp();
  espnow_link = espnow_link_up();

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
    radio_armed = false;
    mecanum_failsafe();
    return;
  }

  // Etat du web
  portENTER_CRITICAL(&mux);
  unsigned long age = millis() - web_last;
  if (web_armed && age > WEB_DISARM_MS) web_armed = false;
  bool w_armed = web_armed;
  float r = web_roll, p = web_pitch, y = web_yaw;
  portEXIT_CRITICAL(&mux);

  // Interrupteur d'armement de chaque radio
  bool elrs_sw = elrs_link && crsf.getChannel(CH_ARM) > CH_ARM_THRESHOLD;
  bool espnow_sw = espnow_link && espnow_channel_us(CH_ARM) > CH_ARM_THRESHOLD;

  // La source courante est-elle encore vivante et armee ?
  bool keep = false;
  switch (source) {
    case CONTROL_ELRS:   keep = elrs_link && radio_armed; break;
    case CONTROL_ESPNOW: keep = espnow_link && radio_armed; break;
    case CONTROL_WEB:    keep = w_armed; break;
    default: break;
  }

  if (!keep) {
    ControlSource next = elrs_link ? CONTROL_ELRS
                       : espnow_link ? CONTROL_ESPNOW
                       : w_armed ? CONTROL_WEB : CONTROL_NONE;
    if (next != source) {
      if (source != CONTROL_NONE)
        Serial.printf("Commande : %s -> %s\n", control_source_name(), source_name(next));
      source = next;
      radio_armed = false;
      // Interrupteur deja en haut au moment de la bascule : il faudra le rebaisser
      rearm_needed = (next == CONTROL_ELRS && elrs_sw) || (next == CONTROL_ESPNOW && espnow_sw);
    }
  }

  switch (source) {
    case CONTROL_ELRS:
    case CONTROL_ESPNOW: {
      bool elrs = source == CONTROL_ELRS;
      bool sw = elrs ? elrs_sw : espnow_sw;
      if (!sw) rearm_needed = false;
      radio_armed = sw && !rearm_needed;
      int roll  = elrs ? crsf.getChannel(CH_ROLL)  : espnow_channel_us(CH_ROLL);
      int pitch = elrs ? crsf.getChannel(CH_PITCH) : espnow_channel_us(CH_PITCH);
      int yaw   = elrs ? crsf.getChannel(CH_YAW)   : espnow_channel_us(CH_YAW);
      mecanum_update(roll, pitch, yaw, radio_armed);
      break;
    }
    case CONTROL_WEB:
      radio_armed = false;
      if (age < WEB_CMD_TIMEOUT_MS) mecanum_drive(r, p, y, true);
      else mecanum_failsafe();
      break;
    default:
      radio_armed = false;
      if (!mecanum_test_running()) mecanum_failsafe();  // essai d'une roue depuis l'app
      break;
  }
}

ControlSource control_source() { return source; }

const char *control_source_name() { return source_name(source); }

bool control_radio_active() { return elrs_link || espnow_link; }

bool control_armed() {
  if (source == CONTROL_ELRS || source == CONTROL_ESPNOW) return radio_armed;
  if (source == CONTROL_WEB) return web_armed;
  return false;
}
