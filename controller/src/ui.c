// Interface sur l'OLED : pages navigables avec GAUCHE / DROITE.
//   0. Radio : lien ESP-NOW, armement, voies 1 à 8, télémétrie du robot
//   1. Joystick USB : axes, chapeau, boutons
//   2. Entrées locales : potentiomètres, ADS1115, croix et boutons auxiliaires
//   3. Infos : identifiant USB, nombre d'axes et de boutons, rapports/s
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "oled.h"
#include "joystick.h"
#include "local_inputs.h"
#include "ble_config.h"
#include "espnow_link.h"
#include "ui.h"

#define N_PAGES 4
#define TLM_FRESH_MS 1000   // télémétrie considérée comme à jour
#define FRAME_MS 40      // 25 images/s

// Repère 2D : (ax, ay) dans -1000..1000, Y vers le haut
static void draw_xy(int x, int y, int size, int16_t ax, int16_t ay, const char *label)
{
    oled_rect(x, y, size, size);
    int c = size / 2;
    oled_pixel(x + c, y + c, true);
    int px = x + c + ax * (c - 2) / 1000;
    int py = y + c + ay * (c - 2) / 1000;   // la plupart des joysticks : Y positif vers l'arrière
    oled_fill(px - 1, py - 1, 3, 3, true);
    oled_text(x + 1, y + size + 1, label);
}

// Barre verticale centrée (-1000..1000)
static void draw_vbar(int x, int y, int w, int h, int16_t v)
{
    oled_rect(x, y, w, h);
    int c = y + h / 2;
    int len = v * (h / 2 - 1) / 1000;
    if (len > 0) oled_fill(x + 1, c - len, w - 2, len, true);
    else         oled_fill(x + 1, c, w - 2, -len, true);
    oled_hline(x - 1, c, w + 2);
}

// Barre horizontale 0..max
static void draw_hbar(int x, int y, int w, int h, int32_t v, int32_t max)
{
    oled_rect(x, y, w, h);
    if (v < 0) v = 0;
    if (v > max) v = max;
    oled_fill(x + 1, y + 1, (w - 2) * v / max, h - 2, true);
}

static void draw_hat(int x, int y, uint8_t hat)
{
    static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    oled_rect(x, y, 15, 15);
    int px = x + 7, py = y + 7;
    if (hat < 8) { px += dx[hat] * 5; py += dy[hat] * 5; }
    oled_fill(px - 1, py - 1, 3, 3, true);
}

static void page_joystick(const joy_state_t *j)
{
    char buf[24];
    if (!j->connected) {
        oled_text(0, 0, "JOYSTICK USB");
        oled_text(0, 24, "Branche un joystick");
        oled_text(0, 34, "sur la prise USB-A");
        return;
    }
    snprintf(buf, sizeof(buf), "%04X:%04X", j->vid, j->pid);
    oled_text(0, 0, buf);
    snprintf(buf, sizeof(buf), "%uA %uB", j->n_axes, j->n_buttons);
    oled_text(80, 0, buf);

    // Axes 0/1 et 2/3 en repères 2D, les suivants en barres verticales
    char lbl[12];
    if (j->n_axes >= 2) {
        snprintf(lbl, sizeof(lbl), "%s%s", joy_axis_name(j->axis_usage[0]), joy_axis_name(j->axis_usage[1]));
        draw_xy(0, 9, 28, j->axis[0], j->axis[1], lbl);
    }
    if (j->n_axes >= 4) {
        snprintf(lbl, sizeof(lbl), "%s%s", joy_axis_name(j->axis_usage[2]), joy_axis_name(j->axis_usage[3]));
        draw_xy(32, 9, 28, j->axis[2], j->axis[3], lbl);
    } else if (j->n_axes == 3) {
        draw_vbar(34, 9, 6, 28, j->axis[2]);
        oled_text(32, 38, joy_axis_name(j->axis_usage[2]));
    }
    for (int i = 4, x = 66; i < j->n_axes && x < 92; i++, x += 8) draw_vbar(x, 9, 6, 28, j->axis[i]);

    if (j->has_hat) draw_hat(110, 9, j->hat);

    // Boutons : grille de 16 par ligne, plein = appuyé
    for (int b = 0; b < j->n_buttons && b < JOY_MAX_BUTTONS; b++) {
        int x = (b % 16) * 8, y = 47 + (b / 16) * 8;
        if (j->buttons & (1u << b)) oled_fill(x, y, 7, 7, true);
        else                        oled_rect(x, y, 7, 7);
    }
}

static void page_local(const local_state_t *l)
{
    char buf[24];
    oled_text(0, 0, "ENTREES LOCALES");

    for (int i = 0; i < N_POTS; i++) {
        snprintf(buf, sizeof(buf), "P%d", i + 1);
        oled_text(0, 10 + i * 9, buf);
        if (l->pot_present[i]) draw_hbar(14, 10 + i * 9, 70, 7, l->pot[i], 4095);
        else                   oled_text(14, 10 + i * 9, "--");
    }
    if (l->ads_present) {
        for (int i = 0; i < N_ADS_CH; i++) {
            snprintf(buf, sizeof(buf), "A%d", i);
            oled_text(0, 28 + i * 9, buf);
            draw_hbar(14, 28 + i * 9, 70, 7, l->ads[i], 26400);   // 3,3 V à ±4,096 V
        }
    } else {
        oled_text(0, 32, "ADS1115 absent");
    }

    // Croix de navigation
    const int cx = 108, cy = 22;
    struct { int dx, dy; button_id_t b; } pad[] = {
        {0, -9, BTN_UP}, {0, 9, BTN_DOWN}, {-9, 0, BTN_LEFT}, {9, 0, BTN_RIGHT}, {0, 0, BTN_OK},
    };
    for (int i = 0; i < 5; i++) {
        int x = cx + pad[i].dx - 3, y = cy + pad[i].dy - 3;
        if (l->buttons & (1 << pad[i].b)) oled_fill(x, y, 7, 7, true);
        else                              oled_rect(x, y, 7, 7);
    }
    // Boutons auxiliaires
    for (int i = 0; i < 4; i++) {
        int x = 92 + i * 9, y = 44;
        if (l->buttons & (1 << (BTN_AUX1 + i))) oled_fill(x, y, 7, 7, true);
        else                                    oled_rect(x, y, 7, 7);
    }
}

static void page_radio(const espnow_status_t *r)
{
    char buf[24];
    oled_text(0, 0, "RADIO");
    if (r->linked) {
        snprintf(buf, sizeof(buf), "lie %02X%02X%02X", r->peer[3], r->peer[4], r->peer[5]);
        oled_text(36, 0, buf);
    } else {
        oled_text(36, 0, "cherche");
    }

    if (r->rc_flags & ESPNOW_RC_ARMED) oled_text_inv(110, 0, "ARM");
    else if (r->rc_flags & ESPNOW_RC_FAILSAFE) oled_text(110, 0, "FS");

    // Voies 1 à 8 en barres horizontales, deux colonnes
    for (int i = 0; i < 8; i++) {
        int x = (i / 4) * 64, y = 10 + (i % 4) * 9;
        snprintf(buf, sizeof(buf), "%d", i + 1);
        oled_text(x, y, buf);
        draw_hbar(x + 8, y, 52, 7, r->ch[i] - CRSF_CH_MIN, CRSF_CH_MAX - CRSF_CH_MIN);
        oled_vline(x + 8 + 26, y - 1, 9);           // repère du centre
    }

    if (r->tlm_valid && r->tlm_age_ms < TLM_FRESH_MS) {
        snprintf(buf, sizeof(buf), "%u.%02uV %u%%", r->vbat_mv / 1000, (r->vbat_mv % 1000) / 10, r->vbat_pct);
        oled_text(0, 47, buf);
        snprintf(buf, sizeof(buf), "LQ%u %ddB", r->lq, r->rssi);
        oled_text(0, 56, buf);
        if (r->robot_flags & ESPNOW_TLM_ARMED) oled_text(92, 47, "R:ARM");
    } else {
        oled_text(0, 47, "Pas de telemetrie");
        snprintf(buf, sizeof(buf), "tx %lu err %lu", (unsigned long)r->sent, (unsigned long)r->send_fail);
        oled_text(0, 56, buf);
    }
}

static void page_info(const joy_state_t *j, uint32_t rate)
{
    char buf[24];
    oled_text(0, 0, "INFOS");
    if (!j->connected) {
        oled_text(0, 12, "Pas de joystick");
        return;
    }
    oled_text(0, 12, j->name[0] ? j->name : "(sans nom)");
    snprintf(buf, sizeof(buf), "VID:PID %04X:%04X", j->vid, j->pid);
    oled_text(0, 22, buf);
    snprintf(buf, sizeof(buf), "Axes %u  Btn %u", j->n_axes, j->n_buttons);
    oled_text(0, 32, buf);
    snprintf(buf, sizeof(buf), "Chapeau %s", j->has_hat ? "oui" : "non");
    oled_text(0, 42, buf);
    snprintf(buf, sizeof(buf), "%lu rapports/s", (unsigned long)rate);
    oled_text(0, 52, buf);
}

static void ui_task(void *arg)
{
    int page = 0;
    joy_state_t j;
    local_state_t l;
    espnow_status_t r;
    uint32_t last_reports = 0, rate = 0;
    TickType_t last_rate = xTaskGetTickCount();

    while (true) {
        button_id_t b;
        // Attente d'un appui au plus une image : l'affichage reste fluide
        if (local_inputs_wait_press(&b, pdMS_TO_TICKS(FRAME_MS))) {
            if (b == BTN_RIGHT) page = (page + 1) % N_PAGES;
            if (b == BTN_LEFT)  page = (page + N_PAGES - 1) % N_PAGES;
        }

        joy_get(&j);
        local_inputs_get(&l);
        espnow_link_get(&r);

        TickType_t now = xTaskGetTickCount();
        if (now - last_rate >= pdMS_TO_TICKS(1000)) {
            rate = j.reports - last_reports;
            last_reports = j.reports;
            last_rate = now;
        }

        oled_clear();
        switch (page) {
        case 0: page_radio(&r); break;
        case 1: page_joystick(&j); break;
        case 2: page_local(&l); break;
        case 3: page_info(&j, rate); break;
        }
        // BLE : « bt » visible, « BT » connecté (au-dessus de l'indicateur de page)
        ble_state_t bs = ble_config_state();
        if (bs != BLE_STATE_OFF) oled_text(OLED_W - 12, OLED_H - 9, bs == BLE_STATE_CONNECTED ? "BT" : "bt");
        // Indicateur de page en bas à droite
        for (int i = 0; i < N_PAGES; i++) oled_fill(OLED_W - 4 * (N_PAGES - i), OLED_H - 1, 2, 1, i == page);
        oled_flush();
    }
}

void ui_start(void)
{
    xTaskCreatePinnedToCore(ui_task, "ui", 4096, NULL, 3, NULL, 1);
}
