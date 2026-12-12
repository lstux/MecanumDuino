#include <string.h>
#include "freertos/FreeRTOS.h"
#include "nvs.h"
#include "esp_log.h"
#include "channels.h"
#include "joystick.h"
#include "local_inputs.h"

static const char *TAG = "channels";

// Calibration par défaut des manches sur ADS1115 (brut, gain ±4,096 V, alimentés en 3,3 V)
#define ADS_CAL_MIN     0
#define ADS_CAL_CENTER  13200
#define ADS_CAL_MAX     26400

#define NVS_NS   "channels"
#define NVS_KEY  "cfg"
#define CFG_VERSION 1

// Gaz max pour accepter l'armement : 10 % de la course
#define ARM_MAX_THROTTLE (CRSF_CH_MIN + (CRSF_CH_MAX - CRSF_CH_MIN) / 10)

static const ch_map_t s_default_map[ESPNOW_NUM_CHANNELS] = {
    {CH_SRC_STICK, 0, false},          // 1 roll
    {CH_SRC_STICK, 1, true},           // 2 pitch : les joysticks donnent Y négatif vers l'avant
    {CH_SRC_STICK, 2, true},           // 3 gaz : sur les manches, gaz à fond = valeur minimale
    {CH_SRC_STICK, 3, false},          // 4 lacet
    {CH_SRC_ARM, 0, false},            // 5 armement
    {CH_SRC_SWITCH, 0, false},         // 6
    {CH_SRC_SWITCH, 1, false},         // 7
    {CH_SRC_SWITCH, 2, false},         // 8
    {CH_SRC_SWITCH, 3, false},         // 9
    {CH_SRC_POT, 0, false},            // 10
    {CH_SRC_POT, 1, false},            // 11
    {CH_SRC_JOY_BUTTON, 4, false},     // 12
    {CH_SRC_JOY_BUTTON, 5, false},     // 13
    {CH_SRC_JOY_BUTTON, 6, false},     // 14
    {CH_SRC_JOY_BUTTON, 7, false},     // 15
    {CH_SRC_JOY_BUTTON, 8, false},     // 16
};

// Boutons locaux de repli pour CH_SRC_SWITCH quand aucun joystick n'est branché
static const button_id_t s_switch_fallback[4] = {BTN_AUX2, BTN_AUX3, BTN_AUX4, BTN_OK};

static ch_config_t s_cfg;
static portMUX_TYPE s_cfg_lock = portMUX_INITIALIZER_UNLOCKED;

static bool s_armed;
static uint8_t s_last_arm_presses;
static bool s_first = true;

// Une valeur normalisée -1000..+1000, ou « absente »
typedef struct { bool valid; int32_t v; } norm_t;

static int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

static norm_t ads_norm(int16_t raw, const ads_cal_t *c)
{
    int32_t r = clamp(raw, c->min, c->max);
    int32_t lo = c->center - c->min, hi = c->max - c->center;
    int32_t v = (r >= c->center) ? (hi > 0 ? (r - c->center) * 1000 / hi : 0)
                                 : (lo > 0 ? (r - c->center) * 1000 / lo : 0);
    return (norm_t){true, v};
}

static norm_t bool_norm(bool on) { return (norm_t){true, on ? 1000 : -1000}; }

static norm_t source_value(const ch_map_t *m, const ads_cal_t *cal, const joy_state_t *j, const local_state_t *l)
{
    norm_t none = {false, 0};
    switch (m->source) {
    case CH_SRC_STICK:
        if (j->connected && m->index < j->n_axes) return (norm_t){true, j->axis[m->index]};
        if (l->ads_present && m->index < N_ADS_CH) return ads_norm(l->ads[m->index], &cal[m->index]);
        return none;
    case CH_SRC_JOY_AXIS:
        if (j->connected && m->index < j->n_axes) return (norm_t){true, j->axis[m->index]};
        return none;
    case CH_SRC_ADS:
        if (l->ads_present && m->index < N_ADS_CH) return ads_norm(l->ads[m->index], &cal[m->index]);
        return none;
    case CH_SRC_POT:
        if (m->index < N_POTS && l->pot_present[m->index]) return (norm_t){true, (int32_t)l->pot[m->index] * 2000 / 4095 - 1000};
        return none;
    case CH_SRC_SWITCH:
        if (j->connected && m->index < j->n_buttons) return bool_norm(j->buttons & (1u << m->index));
        if (!j->connected && m->index < 4) return bool_norm(l->buttons & (1u << s_switch_fallback[m->index]));
        return none;
    case CH_SRC_JOY_BUTTON:
        if (j->connected && m->index < j->n_buttons) return bool_norm(j->buttons & (1u << m->index));
        return none;
    case CH_SRC_LOCAL_BUTTON:
        if (m->index < BTN_COUNT) return bool_norm(l->buttons & (1u << m->index));
        return none;
    case CH_SRC_ARM:
        return bool_norm(s_armed);
    default:
        return none;
    }
}

static uint16_t to_crsf(int32_t v)
{
    v = clamp(v, -1000, 1000);
    return (uint16_t)(CRSF_CH_MIN + (v + 1000) * (CRSF_CH_MAX - CRSF_CH_MIN) / 2000);
}

uint8_t channels_update(uint16_t out[ESPNOW_NUM_CHANNELS])
{
    joy_state_t j;
    local_state_t l;
    joy_get(&j);
    local_inputs_get(&l);
    ch_config_t cfg;
    channels_get_config(&cfg);

    // Il faut au moins une source pour les manches : joystick USB ou ADS1115
    bool sticks_ok = (j.connected && j.n_axes > 0) || l.ads_present;

    for (int i = 0; i < ESPNOW_NUM_CHANNELS; i++) {
        const ch_map_t *m = &cfg.map[i];
        norm_t n = source_value(m, cfg.ads, &j, &l);
        if (!n.valid) {
            // Sans source : centre, sauf les gaz au minimum
            out[i] = (i == CH_THROTTLE) ? CRSF_CH_MIN : CRSF_CH_MID;
            continue;
        }
        out[i] = to_crsf(m->invert ? -n.v : n.v);
    }

    // Armement : bascule à chaque appui sur AUX1
    uint8_t presses = l.presses[BTN_AUX1];
    if (s_first) {
        s_last_arm_presses = presses;
        s_first = false;
    }
    if (presses != s_last_arm_presses) {
        s_last_arm_presses = presses;
        if (s_armed) {
            s_armed = false;
            ESP_LOGI(TAG, "Désarmé");
        } else if (!sticks_ok) {
            ESP_LOGW(TAG, "Armement refusé : aucune entrée pour les manches");
        } else if (out[CH_THROTTLE] > ARM_MAX_THROTTLE) {
            ESP_LOGW(TAG, "Armement refusé : gaz trop hauts (%u)", out[CH_THROTTLE]);
        } else {
            s_armed = true;
            ESP_LOGI(TAG, "Armé");
        }
    }
    // Perte de la source des manches en cours de route : on désarme
    if (s_armed && !sticks_ok) {
        s_armed = false;
        ESP_LOGW(TAG, "Désarmé : plus d'entrée pour les manches");
    }

    // La voie d'armement suit l'état calculé ci-dessus
    for (int i = 0; i < ESPNOW_NUM_CHANNELS; i++)
        if (cfg.map[i].source == CH_SRC_ARM)
            out[i] = to_crsf(cfg.map[i].invert ? (s_armed ? -1000 : 1000) : (s_armed ? 1000 : -1000));

    uint8_t flags = 0;
    if (s_armed) flags |= ESPNOW_RC_ARMED;
    if (!sticks_ok) flags |= ESPNOW_RC_FAILSAFE;
    return flags;
}

void channels_disarm(void) { s_armed = false; }
bool channels_armed(void) { return s_armed; }

// ---------- Configuration ----------

void channels_default_config(ch_config_t *out)
{
    memcpy(out->map, s_default_map, sizeof(out->map));
    for (int i = 0; i < CH_N_ADS; i++) out->ads[i] = (ads_cal_t){ADS_CAL_MIN, ADS_CAL_CENTER, ADS_CAL_MAX};
}

void channels_get_config(ch_config_t *out)
{
    taskENTER_CRITICAL(&s_cfg_lock);
    *out = s_cfg;
    taskEXIT_CRITICAL(&s_cfg_lock);
}

void channels_set_config(const ch_config_t *in)
{
    taskENTER_CRITICAL(&s_cfg_lock);
    s_cfg = *in;
    taskEXIT_CRITICAL(&s_cfg_lock);
}

// Enregistrement : octet de version puis la structure (même firmware des deux côtés)
typedef struct __attribute__((packed)) {
    uint8_t     version;
    ch_config_t cfg;
} nvs_blob_t;

void channels_load(void)
{
    ch_config_t def;
    channels_default_config(&def);
    channels_set_config(&def);

    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) {
        ESP_LOGI(TAG, "Pas de configuration enregistrée : valeurs par défaut");
        return;
    }
    nvs_blob_t blob;
    size_t len = sizeof(blob);
    esp_err_t err = nvs_get_blob(h, NVS_KEY, &blob, &len);
    nvs_close(h);
    if (err == ESP_OK && len == sizeof(blob) && blob.version == CFG_VERSION) {
        channels_set_config(&blob.cfg);
        ESP_LOGI(TAG, "Configuration chargée depuis la NVS");
    } else {
        ESP_LOGW(TAG, "Configuration enregistrée absente ou d'une autre version : valeurs par défaut");
    }
}

esp_err_t channels_save(void)
{
    nvs_blob_t blob = {.version = CFG_VERSION};
    channels_get_config(&blob.cfg);
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    err = nvs_set_blob(h, NVS_KEY, &blob, sizeof(blob));
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    ESP_LOGI(TAG, "Enregistrement de la configuration : %s", esp_err_to_name(err));
    return err;
}
