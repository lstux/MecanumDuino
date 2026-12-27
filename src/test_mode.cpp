#include "espnow_rx.h"
#include "test_mode.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <AlfredoCRSF.h>
#include <FastLED.h>
#include "config.h"
#include "battery.h"
#include "leds.h"
#include "mecanum_wheels.h"
#include "servos.h"
#include "telemetry.h"
#include "wifi_manager.h"
#include "lidar.h"

extern AlfredoCRSF crsf;

#define TEST_MOTOR_MAX_MS 5000
#define TEST_DRIVE_STEP_MS 1500

static bool active = false;
static char line[128];
static uint8_t line_len = 0;

// Vide l'entree et retourne true si une touche a ete pressee (pour arreter un affichage continu)
static bool key_pressed() {
  if (!Serial.available()) return false;
  while (Serial.available()) Serial.read();
  return true;
}

static void print_counts(const char *label) {
  long c[4];
  mecanum_counts(c);
  Serial.printf("%s M1:%6ld  M2:%6ld  M3:%6ld  M4:%6ld\n", label, c[0], c[1], c[2], c[3]);
}

static void cmd_help() {
  Serial.println(
    "Commandes :\n"
    "  status               batterie, lien radio, PCA9685\n"
    "  i2c                  scan du bus I2C\n"
    "  enc                  compteurs encodeurs en continu (tourner les roues a la main, une touche pour arreter)\n"
    "  enc reset            remet les compteurs a 0\n"
    "  motor <1-4> <vit> [ms]  fait tourner un moteur (vit -255..255, defaut 1000 ms) puis affiche les encodeurs\n"
    "  dir                  sens des moteurs et des encodeurs (enregistres dans le robot)\n"
    "  dir <1-4>            inverse le sens du moteur n (la marche avant doit faire avancer le robot)\n"
    "  encdir <1-4>         inverse le comptage de l'encodeur n (avant = compteur qui augmente)\n"
    "  drive                sequence avant/arriere/lateral/rotation via le mixage mecanum (ROUES LEVEES)\n"
    "  stop                 arrete tous les moteurs\n"
    "  crsf                 voies radio en continu (une touche pour arreter)\n"
    "  lidar                mesures lidar en continu (une touche pour arreter)\n"
    "  servo <0-15> <us>    impulsion servo en microsecondes (6 = pan, 7 = tilt : GPIO directes)\n"
    "  servo <0-15> off     coupe l'impulsion\n"
    "  leds                 teste le bandeau (rouge, vert, bleu, blanc)\n"
    "  wifi                 etat du Wi-Fi et reseaux memorises\n"
    "  wifi add <ssid> <mdp>  memorise un reseau (SSID sans espace ; sinon passer par la page web)\n"
    "  wifi del <n>         oublie le reseau n\n"
    "  wifi scan            liste les reseaux 2,4 GHz visibles\n"
    "  wifi on              demarre le Wi-Fi maintenant\n"
    "  exit                 quitte le mode test"
  );
}

static void cmd_status() {
  Serial.printf("Batterie : %.2f V (ADC brut %d)\n", battery_voltage(), analogRead(BATTERY_PIN));
  Serial.printf("Radio    : lien %s\n", crsf.isLinkUp() ? "OK" : "absent");
  Serial.printf("ESP-NOW  : lien %s, LQ %u %%, telecommande %s\n", espnow_link_up() ? "OK" : "absent",
                espnow_lq(), espnow_peer().length() ? espnow_peer().c_str() : "jamais vue");
  Serial.printf("PCA9685  : %s\n", servos_present() ? "OK" : "absent");
  print_counts("Encodeurs:");
}

static void cmd_i2c() {
  uint8_t found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  0x%02X%s\n", addr, addr == PCA9685_ADDR ? " (PCA9685)" : addr == 0x70 ? " (PCA9685 all-call)" : "");
      found++;
    }
  }
  Serial.printf("%d peripherique(s) I2C\n", found);
}

static void cmd_enc() {
  Serial.println("Tournez les roues a la main - une touche pour arreter");
  while (!key_pressed()) {
    print_counts("");
    delay(200);
  }
}

static void cmd_motor(int n, int speed, int ms) {
  if (n < 1 || n > 4) { Serial.println("moteur 1 a 4"); return; }
  ms = constrain(ms, 50, TEST_MOTOR_MAX_MS);
  mecanum_reset_counts();
  Serial.printf("M%d a %d pendant %d ms (une touche pour arreter)\n", n, speed, ms);
  unsigned long t0 = millis();
  mecanum_motor(n, speed);
  while (millis() - t0 < (unsigned long)ms && !key_pressed()) delay(5);
  mecanum_failsafe();
  print_counts("Encodeurs:");
}

static void cmd_dir(const char *what, int n) {
  uint8_t m = mecanum_motor_inverted(), e = mecanum_encoder_inverted();
  if (n >= 1 && n <= 4) {
    if (!strcmp(what, "dir")) m ^= 1 << (n - 1); else e ^= 1 << (n - 1);
    mecanum_set_inverted(m, e);
  }
  Serial.print("Moteurs   :");
  for (int i = 0; i < 4; i++) Serial.printf("  M%d %s", i + 1, (m >> i) & 1 ? "inverse" : "normal ");
  Serial.print("\nEncodeurs :");
  for (int i = 0; i < 4; i++) Serial.printf("  M%d %s", i + 1, (e >> i) & 1 ? "inverse" : "normal ");
  Serial.println();
}

static void cmd_drive() {
  struct { const char *name; int roll, pitch, yaw; } steps[] = {
    { "pitch + (avant)  ", 1500, 2000, 1500 },
    { "pitch - (arriere)", 1500, 1000, 1500 },
    { "roll +           ", 2000, 1500, 1500 },
    { "roll -           ", 1000, 1500, 1500 },
    { "yaw +            ", 1500, 1500, 2000 },
    { "yaw -            ", 1500, 1500, 1000 },
  };
  Serial.println("ROUES LEVEES ! Une touche pour arreter.");
  for (auto &st : steps) {
    mecanum_reset_counts();
    unsigned long t0 = millis();
    bool aborted = false;
    while (millis() - t0 < TEST_DRIVE_STEP_MS) {
      mecanum_update(st.roll, st.pitch, st.yaw, true);
      if (key_pressed()) { aborted = true; break; }
      delay(5);
    }
    mecanum_failsafe();
    print_counts(st.name);
    if (aborted) { Serial.println("Interrompu"); return; }
    delay(300);
  }
}

static void cmd_crsf() {
  Serial.println("Une touche pour arreter");
  unsigned long last = 0;
  while (!key_pressed()) {
    crsf.update();
    if (millis() - last < 200) continue;
    last = millis();
    if (!crsf.isLinkUp()) { Serial.println("lien absent"); continue; }
    const crsfLinkStatistics_t *ls = crsf.getLinkStatistics();
    Serial.printf("LQ %3d RSSI -%3d |", ls->uplink_Link_quality, ls->uplink_RSSI_1);
    for (uint8_t ch = 1; ch <= 8; ch++) Serial.printf(" %4d", crsf.getChannel(ch));
    Serial.println();
  }
}

static void cmd_lidar() {
  Serial.println("Une touche pour arreter");
  unsigned long last = 0;
  while (!key_pressed()) {
    lidar_update();
    if (millis() - last < 500) continue;
    last = millis();
    if (!lidar_ok()) { Serial.printf("pas de trame (trames %lu, erreurs %lu)\n", lidar_frames(), lidar_errors()); continue; }
    int a;
    uint16_t d = lidar_nearest(0, LIDAR_FRONT_HALF_DEG, &a);
    Serial.printf("%.1f tr/s %3d pts | 0:%5d 90:%5d 180:%5d 270:%5d mm | devant %5d mm a %3d | err %lu\n",
                  lidar_rps(), lidar_points(), lidar_distance(0), lidar_distance(90), lidar_distance(180),
                  lidar_distance(270), d, a, lidar_errors());
  }
}

static void cmd_servo(int ch, const char *arg) {
  if (!servos_present() && ch != SERVO_CAM_PAN && ch != SERVO_CAM_TILT) { Serial.println("PCA9685 absent"); return; }
  if (ch < 0 || ch > 15) { Serial.println("sortie 0 a 15"); return; }
  if (strcmp(arg, "off") == 0) { servo_release(ch); Serial.printf("sortie %d coupee\n", ch); return; }
  int us = atoi(arg);
  if (us < 500 || us > 2500) { Serial.println("impulsion 500 a 2500 us"); return; }
  servo_write_us(ch, us);
  Serial.printf("sortie %d -> %d us\n", ch, us);
}

static void cmd_leds() {
  CRGB colors[] = { CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::White };
  const char *names[] = { "rouge", "vert", "bleu", "blanc" };
  for (uint8_t i = 0; i < 4; i++) {
    Serial.println(names[i]);
    leds_fill(colors[i]);
    delay(700);
  }
  leds_fill(CRGB::Black);
}

static void cmd_wifi(const char *arg1, const char *rest) {
  if (!strcmp(arg1, "add")) {
    char ssid[33] = "", pass[64] = "";
    sscanf(rest, "%32s %63s", ssid, pass);
    Serial.println(wifi_add(ssid, pass) ? "reseau memorise (pris en compte au prochain demarrage)"
                                        : "refuse : SSID vide ou mot de passe de 1 a 7 caracteres");
  } else if (!strcmp(arg1, "del")) {
    Serial.println(wifi_remove(atoi(rest)) ? "reseau oublie" : "index invalide");
  } else if (!strcmp(arg1, "scan")) {
    Serial.println("scan (2,4 GHz uniquement)...");
    int n = WiFi.scanNetworks();
    for (int i = 0; i < n; i++)
      Serial.printf("  %-32s %4d dBm  canal %2d%s\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i),
                    WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "  ouvert" : "");
    Serial.printf("%d reseau(x)\n", n < 0 ? 0 : n);
    WiFi.scanDelete();
  } else if (!strcmp(arg1, "on")) {
    wifi_start();
  } else {
    Serial.printf("Wi-Fi : %s %s %s\n", wifi_mode_name(), wifi_current_ssid().c_str(), wifi_ip().c_str());
    for (uint8_t i = 0; i < wifi_count(); i++) Serial.printf("  %d: %s\n", i, wifi_ssid(i).c_str());
  }
}

static void run_command(char *cmd) {
  char word[16] = "", arg1[16] = "", arg2[16] = "", arg3[16] = "";
  sscanf(cmd, "%15s %15s %15s %15s", word, arg1, arg2, arg3);

  if (!strcmp(word, "help") || !strcmp(word, "?")) cmd_help();
  else if (!strcmp(word, "exit")) { active = false; Serial.println("Fin du mode test"); }
  else if (!strcmp(word, "status")) cmd_status();
  else if (!strcmp(word, "i2c")) cmd_i2c();
  else if (!strcmp(word, "enc") && !strcmp(arg1, "reset")) { mecanum_reset_counts(); Serial.println("compteurs a 0"); }
  else if (!strcmp(word, "enc")) cmd_enc();
  else if (!strcmp(word, "motor") && arg2[0]) cmd_motor(atoi(arg1), atoi(arg2), arg3[0] ? atoi(arg3) : 1000);
  else if (!strcmp(word, "dir") || !strcmp(word, "encdir")) cmd_dir(word, arg1[0] ? atoi(arg1) : 0);
  else if (!strcmp(word, "drive")) cmd_drive();
  else if (!strcmp(word, "stop")) { mecanum_failsafe(); Serial.println("moteurs arretes"); }
  else if (!strcmp(word, "crsf")) cmd_crsf();
  else if (!strcmp(word, "lidar")) cmd_lidar();
  else if (!strcmp(word, "servo") && arg2[0]) cmd_servo(atoi(arg1), arg2);
  else if (!strcmp(word, "leds")) cmd_leds();
  else if (!strcmp(word, "wifi")) {
    // le reste de la ligne apres "wifi <sous-commande> "
    const char *rest = strstr(cmd, arg1);
    rest = rest && arg1[0] ? rest + strlen(arg1) : "";
    while (*rest == ' ') rest++;
    cmd_wifi(arg1, rest);
  }
  else if (word[0]) Serial.printf("Commande inconnue : %s (help)\n", word);
}

bool test_mode_active() { return active; }

bool test_mode_update() {
  while (Serial.available()) {
    char c = Serial.read();
    // Echo local : les terminaux serie n'affichent pas ce qu'on tape
    if (c == '\b' || c == 0x7f) {
      if (line_len > 0) { line_len--; Serial.print("\b \b"); }
      continue;
    }
    if (c != '\n' && c != '\r') {
      if (c >= ' ' && line_len < sizeof(line) - 1) { line[line_len++] = c; Serial.print(c); }
      continue;
    }
    if (line_len == 0) {
      if (c == '\r' && active) Serial.print("\n> ");
      continue;
    }
    Serial.println();
    line[line_len] = 0;
    line_len = 0;

    if (!active) {
      if (!strcmp(line, "test")) {
        active = true;
        mecanum_failsafe();
        Serial.println("Mode test : conduite radio desactivee, moteurs arretes.");
        cmd_help();
        Serial.print("> ");
      }
      continue;
    }
    run_command(line);
    if (active) Serial.print("> ");
  }
  if (active) {
    crsf.update();
    telemetry_update(crsf);
    leds_animation(crsf.isLinkUp(), LEDS_ANIMATION_OFF);
  }
  return active;
}
