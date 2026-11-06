#include "telemetry.h"
#include "config.h"
#include "battery.h"

static float filtered_voltage = -1;

static uint8_t battery_percent(float v) {
  float p = (v - BATTERY_EMPTYVOLTAGE) / (BATTERY_FULLVOLTAGE - BATTERY_EMPTYVOLTAGE) * 100.0;
  return (uint8_t)constrain(p, 0.0f, 100.0f);
}

static void send_battery(AlfredoCRSF &crsf, float voltage) {
  // Charge utile CRSF 0x08, big endian : tension (V*10, 16 bits), courant (A*10, 16 bits),
  // capacite consommee (mAh, 24 bits), restant (%, 8 bits)
  uint16_t dv = (uint16_t)(voltage * 10.0f + 0.5f);
  uint8_t payload[8] = {
    (uint8_t)(dv >> 8), (uint8_t)dv,
    0, 0,      // pas de capteur de courant
    0, 0, 0,   // ni de capacite consommee
    battery_percent(voltage)
  };
  crsf.queuePacket(CRSF_SYNC_BYTE, CRSF_FRAMETYPE_BATTERY_SENSOR, payload, sizeof(payload));
}

void telemetry_update(AlfredoCRSF &crsf) {
  static unsigned long last_sample = 0, last_send = 0;
  unsigned long now = millis();

  // Lissage de l'ADC (bruite sur l'ESP32) : moyenne glissante exponentielle, 1 mesure / 20 ms
  if (now - last_sample >= 20) {
    last_sample = now;
    float v = battery_voltage();
    filtered_voltage = filtered_voltage < 0 ? v : filtered_voltage * 0.9f + v * 0.1f;
  }

  if (now - last_send >= TELEMETRY_INTERVAL_MS && crsf.isLinkUp()) {
    last_send = now;
    send_battery(crsf, filtered_voltage);
  }
}

float telemetry_battery_voltage() { return filtered_voltage < 0 ? battery_voltage() : filtered_voltage; }
uint8_t telemetry_battery_percent() { return battery_percent(telemetry_battery_voltage()); }
