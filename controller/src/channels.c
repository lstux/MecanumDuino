#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "channels.h"
#include "joystick.h"
#include "local_inputs.h"

static const char *TAG = "channels";

// Calibration des manches sur ADS1115 (brut, gain ±4,096 V, alimentés en 3,3 V)
#define ADS_CAL_MIN     0
#define ADS_CAL_CENTER  13200
#define ADS_CAL_MAX     26400

// Gaz max pour accepter l'armement : 10 % de la course
#define ARM_MAX_THROTTLE (CRSF_CH_MIN + (CRSF_CH_MAX - CRSF_CH_MIN) / 10)

ch_map_t g_ch_map[ESPNOW_NUM_CHANNELS] = {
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

static bool s_armed;
static uint8_t s_last_arm_presses;
static bool s_first = true;

// Une valeur normalisée -1000..+1000, ou « absente »
typedef struct { bool valid; int32_t v; } norm_t;

static int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

static norm_t ads_norm(int16_t raw)
{
    int32_t r = clamp(raw, ADS_CAL_MIN, ADS_CAL_MAX);
    int32_t v = (r >= ADS_CAL_CENTER)
        ? (r - ADS_CAL_CENTER) * 1000 / (ADS_CAL_MAX - ADS_CAL_CENTER)
        : (r - ADS_CAL_CENTER) * 1000 / (ADS_CAL_CENTER - ADS_CAL_MIN);
    return (norm_t){true, v};
}

static norm_t bool_norm(bool on) { return (norm_t){true, on ? 1000 : -1000}; }

static norm_t source_value(const ch_map_t *m, const joy_state_t *j, const local_state_t *l)
{
    norm_t none = {false, 0};
    switch (m->source) {
    case CH_SRC_STICK:
        if (j->connected && m->index < j->n_axes) return (norm_t){true, j->axis[m->index]};
        if (l->ads_present && m->index < N_ADS_CH) return ads_norm(l->ads[m->index]);
        return none;
    case CH_SRC_JOY_AXIS:
        if (j->connected && m->index < j->n_axes) return (norm_t){true, j->axis[m->index]};
        return none;
    case CH_SRC_ADS:
        if (l->ads_present && m->index < N_ADS_CH) return ads_norm(l->ads[m->index]);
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

    // Il faut au moins une source pour les manches : joystick USB ou ADS1115
    bool sticks_ok = (j.connected && j.n_axes > 0) || l.ads_present;

    for (int i = 0; i < ESPNOW_NUM_CHANNELS; i++) {
        const ch_map_t *m = &g_ch_map[i];
        norm_t n = source_value(m, &j, &l);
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
        if (g_ch_map[i].source == CH_SRC_ARM)
            out[i] = to_crsf(g_ch_map[i].invert ? (s_armed ? -1000 : 1000) : (s_armed ? 1000 : -1000));

    uint8_t flags = 0;
    if (s_armed) flags |= ESPNOW_RC_ARMED;
    if (!sticks_ok) flags |= ESPNOW_RC_FAILSAFE;
    return flags;
}

void channels_disarm(void) { s_armed = false; }
bool channels_armed(void) { return s_armed; }
