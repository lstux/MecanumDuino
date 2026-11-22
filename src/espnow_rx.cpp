#include "espnow_rx.h"
#include "config.h"
#include "telemetry.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <espnow_proto.h>

#define ESPNOW_TLM_INTERVAL_MS 100

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t bind_id;

// Ecrit par le callback de reception (tache Wi-Fi), lu par loop : protege par mux
static uint16_t channels[ESPNOW_NUM_CHANNELS];
static uint8_t rc_flags = ESPNOW_RC_FAILSAFE;
static unsigned long last_rx = 0;
static bool ever_rx = false;
static uint8_t peer_mac[6];
static bool peer_seen = false;
static uint16_t rx_count = 0;

// Utilise seulement depuis loop
static uint8_t added_mac[6];
static bool peer_added = false;
static uint8_t lq = 0;
static uint16_t tlm_seq = 0;

static void handle_rx(const uint8_t *mac, const uint8_t *data, int len) {
  if (len <= 0 || espnow_check(data, len, bind_id) != ESPNOW_TYPE_RC) return;
  espnow_rc_t p;
  memcpy(&p, data, sizeof(p));
  portENTER_CRITICAL(&mux);
  memcpy(channels, p.ch, sizeof(channels));
  rc_flags = p.flags;
  last_rx = millis();
  ever_rx = true;
  memcpy(peer_mac, mac, 6);
  peer_seen = true;
  rx_count++;
  portEXIT_CRITICAL(&mux);
}

// La signature du callback a change avec ESP-IDF 5 (Arduino-ESP32 3.x)
#if ESP_IDF_VERSION_MAJOR >= 5
static void on_recv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
  handle_rx(info->src_addr, data, len);
}
#else
static void on_recv(const uint8_t *mac, const uint8_t *data, int len) {
  handle_rx(mac, data, len);
}
#endif

void espnow_begin() {
  bind_id = espnow_bind_id(ESPNOW_BIND_PHRASE);
  for (auto &c : channels) c = CRSF_CH_MID;

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);   // sans ca, le modem s'endort et rate des trames
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW : echec d'initialisation");
    return;
  }
  esp_now_register_recv_cb(on_recv);
  Serial.printf("ESP-NOW : canal %d, appairage 0x%08lX, MAC %s\n", ESPNOW_CHANNEL,
                (unsigned long)bind_id, WiFi.macAddress().c_str());
}

static void update_peer() {
  uint8_t mac[6];
  bool seen;
  portENTER_CRITICAL(&mux);
  seen = peer_seen;
  memcpy(mac, peer_mac, 6);
  portEXIT_CRITICAL(&mux);
  if (!seen || (peer_added && !memcmp(mac, added_mac, 6))) return;

  if (peer_added) esp_now_del_peer(added_mac);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, mac, 6);
  peer.channel = 0;           // canal courant
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;
  peer_added = esp_now_add_peer(&peer) == ESP_OK;
  memcpy(added_mac, mac, 6);
  Serial.printf("ESP-NOW : telecommande %s\n", espnow_peer().c_str());
}

void espnow_update(bool armed) {
  static unsigned long lq_t0 = 0, last_tlm = 0;
  unsigned long now = millis();

  update_peer();

  if (now - lq_t0 >= 1000) {
    lq_t0 = now;
    portENTER_CRITICAL(&mux);
    uint16_t n = rx_count;
    rx_count = 0;
    portEXIT_CRITICAL(&mux);
    lq = n > 100 ? 100 : n;
  }

  if (peer_added && espnow_link_up() && now - last_tlm >= ESPNOW_TLM_INTERVAL_MS) {
    last_tlm = now;
    espnow_tlm_t t;
    espnow_build_tlm(&t, bind_id, tlm_seq++,
                     (uint16_t)(telemetry_battery_voltage() * 1000.0f + 0.5f),
                     telemetry_battery_percent(), armed ? ESPNOW_TLM_ARMED : 0, lq);
    esp_now_send(added_mac, (const uint8_t *)&t, sizeof(t));
  }
}

bool espnow_link_up() {
  portENTER_CRITICAL(&mux);
  bool up = ever_rx && millis() - last_rx < ESPNOW_FAILSAFE_MS && !(rc_flags & ESPNOW_RC_FAILSAFE);
  portEXIT_CRITICAL(&mux);
  return up;
}

int espnow_channel_us(uint8_t ch) {
  if (ch < 1 || ch > ESPNOW_NUM_CHANNELS) return 1500;
  portENTER_CRITICAL(&mux);
  int v = channels[ch - 1];
  portEXIT_CRITICAL(&mux);
  // Meme conversion que CRSF : 172..1811 -> 988..2012 us
  return 1500 + (v - CRSF_CH_MID) * 5 / 8;
}

uint8_t espnow_lq() { return lq; }

String espnow_peer() {
  uint8_t mac[6];
  bool seen;
  portENTER_CRITICAL(&mux);
  seen = peer_seen;
  memcpy(mac, peer_mac, 6);
  portEXIT_CRITICAL(&mux);
  if (!seen) return String();
  char s[18];
  snprintf(s, sizeof(s), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(s);
}
