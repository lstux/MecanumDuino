#include "web_server.h"
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Update.h>
#include <LittleFS.h>
#include <AlfredoCRSF.h>
#include "config.h"
#include "control.h"
#include "espnow_rx.h"
#include "mecanum_wheels.h"
#include "servos.h"
#include "telemetry.h"
#include "wifi_manager.h"
#include "web_page.h"
#include "test_mode.h"
#include "lidar.h"

extern AlfredoCRSF crsf;

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");
static bool update_ok = false;
static String update_error;

#define WS_STATUS_INTERVAL_MS 250

static String param(AsyncWebServerRequest *req, const char *name) {
  if (req->hasParam(name, true)) return req->getParam(name, true)->value();
  if (req->hasParam(name)) return req->getParam(name)->value();
  return String();
}

static void send_result(AsyncWebServerRequest *req, bool ok, const char *error = "refuse") {
  if (ok) req->send(200, "application/json", "{\"ok\":true}");
  else req->send(409, "application/json", String("{\"ok\":false,\"error\":\"") + error + "\"}");
}

static const char *refusal() {
  if (crsf.isLinkUp()) return "radio ELRS active";
  if (espnow_link_up()) return "telecommande ESP-NOW active";
  if (test_mode_active()) return "mode test actif";
  return "non arme";
}

static String status_json() {
  JsonDocument doc;
  doc["bat"] = serialized(String(telemetry_battery_voltage(), 2));
  doc["bat_pct"] = telemetry_battery_percent();
  doc["src"] = control_source_name();
  doc["armed"] = control_armed();
  doc["test"] = test_mode_active();
  JsonObject elrs = doc["elrs"].to<JsonObject>();
  elrs["link"] = crsf.isLinkUp();
  if (crsf.isLinkUp()) {
    elrs["lq"] = crsf.getLinkStatistics()->uplink_Link_quality;
    elrs["rssi"] = -(int)crsf.getLinkStatistics()->uplink_RSSI_1;
  }
  JsonObject en = doc["espnow"].to<JsonObject>();
  en["link"] = espnow_link_up();
  if (espnow_link_up()) en["lq"] = espnow_lq();
  en["peer"] = espnow_peer();
  long c[4];
  mecanum_counts(c);
  JsonArray enc = doc["enc"].to<JsonArray>();
  for (long v : c) enc.add(v);
  doc["pca"] = servos_present();
  JsonObject lid = doc["lidar"].to<JsonObject>();
  lid["ok"] = lidar_ok();
  if (lidar_ok()) {
    int a;
    lid["rps"] = serialized(String(lidar_rps(), 1));
    lid["pts"] = lidar_points();
    lid["front"] = lidar_nearest(0, LIDAR_FRONT_HALF_DEG, &a);
    lid["front_deg"] = a;
  }
  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["mode"] = wifi_mode_name();
  wifi["ssid"] = wifi_current_ssid();
  wifi["ip"] = wifi_ip();
  wifi["rssi"] = wifi_rssi();
  doc["uptime"] = millis() / 1000;
  String out;
  serializeJson(doc, out);
  return out;
}

static void handle_ws_message(const char *data, size_t len) {
  JsonDocument doc;
  if (deserializeJson(doc, data, len)) return;
  const char *t = doc["t"] | "";
  if (!strcmp(t, "drive")) control_web_drive(doc["roll"] | 0.0f, doc["pitch"] | 0.0f, doc["yaw"] | 0.0f);
  else if (!strcmp(t, "arm")) {
    bool on = doc["on"] | false;
    if (!(on && test_mode_active())) control_web_arm(on);
  }
  else if (!strcmp(t, "servo")) control_web_servo(doc["ch"] | 255, doc["us"] | 0);
}

static void on_ws_event(AsyncWebSocket *, AsyncWebSocketClient *client, AwsEventType type,
                        void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    client->text(status_json());
  } else if (type == WS_EVT_DISCONNECT) {
    // Page fermee ou reseau perdu : on desarme par securite (meme si d'autres pages restent ouvertes)
    control_web_disarm();
  } else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
      handle_ws_message((const char *)data, len);
  }
}

static void setup_api() {
  // 360 distances en mm (index = degre, 0 = pas de mesure) du dernier tour
  server.on("/api/lidar", HTTP_GET, [](AsyncWebServerRequest *req) {
    String out;
    out.reserve(360 * 5 + 2);
    out += '[';
    for (int a = 0; a < 360; a++) { if (a) out += ','; out += lidar_distance(a); }
    out += ']';
    req->send(200, "application/json", out);
  });
  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "application/json", status_json());
  });

  server.on("/api/arm", HTTP_POST, [](AsyncWebServerRequest *req) {
    bool on = param(req, "on") == "1";
    send_result(req, !(on && test_mode_active()) && control_web_arm(on), refusal());
  });

  // Sens des moteurs et des encodeurs : masques de 4 bits (bit 0 = M1)
  server.on("/api/motors", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    JsonArray m = doc["motors"].to<JsonArray>(), e = doc["encoders"].to<JsonArray>();
    for (int i = 0; i < 4; i++) {
      m.add((mecanum_motor_inverted() >> i) & 1);
      e.add((mecanum_encoder_inverted() >> i) & 1);
    }
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });
  // Modifiable seulement desarme, sans radio et hors mode test
  auto motors_refusal = []() -> const char * {
    if (control_armed()) return "robot arme";
    if (crsf.isLinkUp() || espnow_link_up()) return "radio active";
    if (test_mode_active()) return "mode test actif";
    return nullptr;
  };
  server.on("/api/motors", HTTP_POST, [motors_refusal](AsyncWebServerRequest *req) {
    const char *why = motors_refusal();
    if (why || !req->hasParam("motors", true) || !req->hasParam("encoders", true)) {
      send_result(req, false, why ? why : "parametres motors et encoders attendus");
      return;
    }
    mecanum_set_inverted(param(req, "motors").toInt(), param(req, "encoders").toInt());
    send_result(req, true);
  });
  server.on("/api/motortest", HTTP_POST, [motors_refusal](AsyncWebServerRequest *req) {
    const char *why = motors_refusal();
    int n = param(req, "n").toInt();
    if (why || n < 1 || n > 4) { send_result(req, false, why ? why : "moteur 1 a 4"); return; }
    mecanum_test_start(n, param(req, "dir").toInt() < 0 ? -1 : 1);
    send_result(req, true);
  });

  server.on("/api/stop", HTTP_POST, [](AsyncWebServerRequest *req) {
    control_web_disarm();
    send_result(req, true);
  });

  server.on("/api/drive", HTTP_POST, [](AsyncWebServerRequest *req) {
    bool ok = control_web_drive(param(req, "roll").toFloat(), param(req, "pitch").toFloat(),
                                param(req, "yaw").toFloat());
    send_result(req, ok, refusal());
  });

  server.on("/api/servo", HTTP_POST, [](AsyncWebServerRequest *req) {
    String us = param(req, "us");
    bool ok = control_web_servo(param(req, "ch").toInt(), us == "off" ? 0 : us.toInt());
    send_result(req, ok, control_radio_active() ? refusal() : "parametres invalides");
  });

  server.on("/api/wifi", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    JsonArray nets = doc["saved"].to<JsonArray>();
    for (uint8_t i = 0; i < wifi_count(); i++) nets.add(wifi_ssid(i));
    doc["max"] = WIFI_MAX_NETWORKS;
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  server.on("/api/wifi/add", HTTP_POST, [](AsyncWebServerRequest *req) {
    send_result(req, wifi_add(param(req, "ssid"), param(req, "pass")),
                "SSID vide ou mot de passe invalide (8 a 63 caracteres, ou vide)");
  });

  server.on("/api/wifi/del", HTTP_POST, [](AsyncWebServerRequest *req) {
    send_result(req, wifi_remove(param(req, "i").toInt()), "index invalide");
  });

  server.on("/api/wifi/scan", HTTP_GET, [](AsyncWebServerRequest *req) {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_FAILED) {
      WiFi.scanNetworks(true);
      req->send(202, "application/json", "{\"scanning\":true}");
      return;
    }
    if (n == WIFI_SCAN_RUNNING) {
      req->send(202, "application/json", "{\"scanning\":true}");
      return;
    }
    JsonDocument doc;
    JsonArray nets = doc["networks"].to<JsonArray>();
    for (int i = 0; i < n; i++) {
      JsonObject o = nets.add<JsonObject>();
      o["ssid"] = WiFi.SSID(i);
      o["rssi"] = WiFi.RSSI(i);
      o["open"] = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  // Mise a jour du firmware : POST multipart du fichier firmware.bin
  server.on("/update", HTTP_POST,
    [](AsyncWebServerRequest *req) {
      AsyncWebServerResponse *res = req->beginResponse(update_ok ? 200 : 500, "text/plain",
        update_ok ? String("OK, redemarrage") : "Echec : " + update_error);
      res->addHeader("Connection", "close");
      req->send(res);
      if (update_ok) {
        delay(500);
        ESP.restart();
      }
      control_lock(false);
    },
    [](AsyncWebServerRequest *req, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
      if (index == 0) {
        update_ok = false;
        update_error = "";
        if (control_armed()) { update_error = "robot arme"; return; }
        control_lock(true);
        // ?fs=1 : image LittleFS de l'interface (littlefs.bin), sinon le firmware
        bool fs = req->hasParam("fs");
        Serial.printf("Mise a jour %s : %s\n", fs ? "de l'interface" : "du firmware", filename.c_str());
        if (fs) LittleFS.end();
        if (!Update.begin(UPDATE_SIZE_UNKNOWN, fs ? U_SPIFFS : U_FLASH)) { update_error = Update.errorString(); return; }
      }
      if (!Update.isRunning()) return;
      if (Update.write(data, len) != len) { update_error = Update.errorString(); Update.abort(); return; }
      if (final) {
        update_ok = Update.end(true);
        if (!update_ok) update_error = Update.errorString();
      }
    });
}

void web_server_begin() {
  ws.onEvent(on_ws_event);
  server.addHandler(&ws);
  // Ancienne page, toujours disponible (et page d'accueil si l'interface n'est pas flashée)
  server.on("/classic", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "text/html", WEB_PAGE);
  });
  setup_api();
  // Interface tablette (PWA) depuis LittleFS, partition « spiffs » (image construite depuis data/)
  bool ui = LittleFS.begin(false, "/littlefs", 10, "spiffs") && LittleFS.exists("/index.html");
  if (ui) {
    server.serveStatic("/", LittleFS, "/").setDefaultFile("index.html").setCacheControl("no-cache");
  } else {
    Serial.println("Interface tablette absente de LittleFS : ancienne page sur /");
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) { req->send(200, "text/html", WEB_PAGE); });
  }
  server.onNotFound([](AsyncWebServerRequest *req) { req->send(404, "text/plain", "Not found"); });
  server.begin();
}

void web_server_update() {
  static unsigned long last = 0;
  if (millis() - last < WS_STATUS_INTERVAL_MS) return;
  last = millis();
  ws.cleanupClients();
  if (ws.count()) ws.textAll(status_json());
}
