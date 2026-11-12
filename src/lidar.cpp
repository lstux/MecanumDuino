#include "lidar.h"
#include "config.h"
#include "pins_config.h"

// Trame (little endian) : AA 55 | CT | LSN | FSA | LSA | CS | LSN x Si
//   CT bit0 = debut de tour ; angle = (FSA >> 1) / 64 deg ; distance = Si / 4 mm (0 = pas de mesure)
//   CS = XOR des mots 16 bits : 0x55AA, FSA, (LSN<<8 | CT), LSA, Si...
// Meme decodeur que tools/lidar_ydlidar.py et tools/lidar_viewer.html

#define LIDAR_FRAME_MAX (10 + 2 * 255)

// UART0 : libre car la console passe par l'USB natif (ARDUINO_USB_CDC_ON_BOOT=1)
static HardwareSerial &LidarSerial = Serial0;

static uint8_t buf[LIDAR_FRAME_MAX];
static uint16_t len = 0;

static uint16_t work[360];           // tour en cours, minimum par degre
static uint16_t pub[360];            // dernier tour complet
static uint16_t work_points = 0, pub_points = 0;
static bool in_rev = false;
static unsigned long last_frame = 0, last_rev = 0;
static float rps = 0;
static uint32_t frames = 0, errors = 0;

static inline uint16_t u16(const uint8_t *p) { return p[0] | (p[1] << 8); }

static void end_revolution() {
  unsigned long now = millis();
  if (in_rev) {
    memcpy(pub, work, sizeof(pub));
    pub_points = work_points;
    if (last_rev) {
      float r = 1000.0f / (now - last_rev);
      rps = rps ? rps * 0.8f + r * 0.2f : r;
    }
  }
  last_rev = now;
  memset(work, 0, sizeof(work));
  work_points = 0;
  in_rev = true;
}

static void process_frame() {
  uint8_t ct = buf[2], lsn = buf[3];
  uint16_t fsa = u16(buf + 4), lsa = u16(buf + 6), cs = u16(buf + 8);
  uint16_t x = 0x55AA ^ fsa ^ ((lsn << 8) | ct) ^ lsa;
  for (uint8_t k = 0; k < lsn; k++) x ^= u16(buf + 10 + 2 * k);
  if (x != cs) { errors++; return; }
  frames++;
  last_frame = millis();

  if (ct & 1) { end_revolution(); return; }
  if (!in_rev) return;

  float a1 = (fsa >> 1) / 64.0f;
  float span = fmodf((lsa >> 1) / 64.0f - a1 + 360.0f, 360.0f);
  for (uint8_t k = 0; k < lsn; k++) {
    uint16_t s = u16(buf + 10 + 2 * k);
    if (!s) continue;
    float d = s / 4.0f;
    float a = a1 + (lsn > 1 ? span * k / (lsn - 1) : 0);
#if LIDAR_ANGLE_CORRECTION
    a += atanf(21.8f * (155.3f - d) / (155.3f * d)) * 180.0f / PI;
#endif
    int deg = ((int)lroundf(a) % 360 + 360) % 360;
    uint16_t mm = (uint16_t)d;
    if (!work[deg] || mm < work[deg]) work[deg] = mm;
    work_points++;
  }
}

void lidar_begin() {
  LidarSerial.setRxBufferSize(2048);
  LidarSerial.begin(LIDAR_BAUDRATE, SERIAL_8N1, LIDAR_RX_PIN, -1);
}

void lidar_update() {
  while (LidarSerial.available()) {
    uint8_t b = LidarSerial.read();
    if (len == 0 && b != 0xAA) continue;
    if (len == 1 && b != 0x55) { len = (b == 0xAA) ? 1 : 0; continue; }
    buf[len++] = b;
    if (len >= 4 && len == 10 + 2 * buf[3]) {
      process_frame();
      len = 0;
    }
  }
}

bool lidar_ok() { return last_frame && millis() - last_frame < 500; }

uint16_t lidar_distance(int deg) { return pub[((deg % 360) + 360) % 360]; }

uint16_t lidar_nearest(int center_deg, int half_width_deg, int *angle_out) {
  uint16_t best = 0;
  int best_a = 0;
  for (int a = center_deg - half_width_deg; a <= center_deg + half_width_deg; a++) {
    uint16_t d = lidar_distance(a);
    if (d && (!best || d < best)) { best = d; best_a = ((a % 360) + 360) % 360; }
  }
  if (angle_out) *angle_out = best_a;
  return best;
}

float lidar_rps() { return lidar_ok() ? rps : 0; }
uint16_t lidar_points() { return pub_points; }
uint32_t lidar_frames() { return frames; }
uint32_t lidar_errors() { return errors; }
