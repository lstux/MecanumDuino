#include "wifi_manager.h"
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include "config.h"
#include "control.h"
#include "web_server.h"

static Preferences prefs;
static String ssids[WIFI_MAX_NETWORKS];
static String passes[WIFI_MAX_NETWORKS];
static uint8_t count = 0;
static bool loaded = false;

static volatile bool started = false;
static const char *volatile mode_name = "off";
static String ap_ssid;

static void load() {
  if (loaded) return;
  prefs.begin("wifi", true);
  count = min((int)prefs.getUChar("n", 0), WIFI_MAX_NETWORKS);
  for (uint8_t i = 0; i < count; i++) {
    ssids[i]  = prefs.getString(("s" + String(i)).c_str(), "");
    passes[i] = prefs.getString(("p" + String(i)).c_str(), "");
  }
  prefs.end();
  loaded = true;
}

static void save() {
  prefs.begin("wifi", false);
  prefs.clear();
  prefs.putUChar("n", count);
  for (uint8_t i = 0; i < count; i++) {
    prefs.putString(("s" + String(i)).c_str(), ssids[i]);
    prefs.putString(("p" + String(i)).c_str(), passes[i]);
  }
  prefs.end();
}

uint8_t wifi_count() { load(); return count; }
String wifi_ssid(uint8_t i) { load(); return i < count ? ssids[i] : String(); }

bool wifi_add(const String &ssid, const String &pass) {
  load();
  if (ssid.isEmpty() || ssid.length() > 32 || pass.length() > 63) return false;
  if (!pass.isEmpty() && pass.length() < 8) return false;
  for (uint8_t i = 0; i < count; i++) {
    if (ssids[i] == ssid) { passes[i] = pass; save(); return true; }
  }
  if (count == WIFI_MAX_NETWORKS) { // plein : on oublie le plus ancien
    for (uint8_t i = 1; i < count; i++) { ssids[i - 1] = ssids[i]; passes[i - 1] = passes[i]; }
    count--;
  }
  ssids[count] = ssid;
  passes[count] = pass;
  count++;
  save();
  return true;
}

bool wifi_remove(uint8_t i) {
  load();
  if (i >= count) return false;
  for (uint8_t j = i + 1; j < count; j++) { ssids[j - 1] = ssids[j]; passes[j - 1] = passes[j]; }
  count--;
  save();
  return true;
}

const char *wifi_mode_name() { return mode_name; }

String wifi_ip() {
  if (!strcmp(mode_name, "sta")) return WiFi.localIP().toString();
  if (!strcmp(mode_name, "ap")) return WiFi.softAPIP().toString();
  return String();
}

String wifi_current_ssid() {
  if (!strcmp(mode_name, "sta")) return WiFi.SSID();
  if (!strcmp(mode_name, "ap")) return ap_ssid;
  return String();
}

int wifi_rssi() { return !strcmp(mode_name, "sta") ? WiFi.RSSI() : 0; }

static void setup_ota() {
  ArduinoOTA.setHostname(WIFI_HOSTNAME);
  ArduinoOTA.onStart([]() { control_lock(true); });
  ArduinoOTA.onError([](ota_error_t) { control_lock(false); });
  ArduinoOTA.begin();
}

static void wifi_task(void *) {
  load();
  WiFiMulti multi;
  bool sta = false;

  WiFi.persistent(false);
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    Serial.printf("Wi-Fi : echec %.*s (raison %d)\n", info.wifi_sta_disconnected.ssid_len,
                  (const char *)info.wifi_sta_disconnected.ssid, info.wifi_sta_disconnected.reason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  if (count > 0) {
    mode_name = "connecting";
    WiFi.mode(WIFI_STA);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    for (uint8_t i = 0; i < count; i++) multi.addAP(ssids[i].c_str(), passes[i].c_str());
    unsigned long t0 = millis();
    while (millis() - t0 < WIFI_STA_TIMEOUT_MS) {
      if (multi.run(5000) == WL_CONNECTED) { sta = true; break; }
      vTaskDelay(pdMS_TO_TICKS(200));
    }
  }

  if (sta) {
    mode_name = "sta";
    Serial.printf("Wi-Fi : connecte a %s, http://%s.local (%s)\n",
                  WiFi.SSID().c_str(), WIFI_HOSTNAME, WiFi.localIP().toString().c_str());
  } else {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char suffix[5];
    snprintf(suffix, sizeof(suffix), "%02X%02X", mac[4], mac[5]);
    ap_ssid = String(WIFI_AP_SSID_PREFIX) + suffix;
    // AP + STA : l'interface STA reste active pour ESP-NOW, sur le canal de l'AP
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(ap_ssid.c_str(), WIFI_AP_PASSWORD, ESPNOW_CHANNEL);
    mode_name = "ap";
    Serial.printf("Wi-Fi : point d'acces %s (mot de passe %s), http://%s\n",
                  ap_ssid.c_str(), WIFI_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
  }

  MDNS.begin(WIFI_HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  setup_ota();
  web_server_begin();

  for (;;) {
    ArduinoOTA.handle();
    web_server_update();
    if (sta && WiFi.status() != WL_CONNECTED) {
      mode_name = "connecting";
      if (multi.run(5000) == WL_CONNECTED) mode_name = "sta";
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void wifi_start() {
  if (started) return;
  started = true;
  Serial.println("Wi-Fi : demarrage");
  xTaskCreatePinnedToCore(wifi_task, "wifi", 8192, nullptr, 1, nullptr, 0);
}

bool wifi_started() { return started; }
