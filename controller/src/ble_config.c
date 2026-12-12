#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "esp_app_desc.h"
#include "driver/gpio.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "pins.h"
#include "ble_config.h"
#include "channels.h"
#include "joystick.h"
#include "local_inputs.h"
#include "espnow_link.h"

static const char *TAG = "ble";

#define PIN_BOOT         0
#define STATUS_PERIOD_MS 100
#define WIRE_VERSION     1

// UUID 8d1f00NN-6a3e-4c2b-9f4e-6d6563615243, octets dans l'ordre petit-boutiste de NimBLE
#define CFG_UUID(n) BLE_UUID128_INIT(0x43, 0x52, 0x61, 0x63, 0x65, 0x6d, 0x4e, 0x9f, \
                                     0x2b, 0x4c, 0x3e, 0x6a, (n), 0x00, 0x1f, 0x8d)
static const ble_uuid128_t s_uuid_svc    = CFG_UUID(0x01);
static const ble_uuid128_t s_uuid_info   = CFG_UUID(0x02);
static const ble_uuid128_t s_uuid_status = CFG_UUID(0x03);
static const ble_uuid128_t s_uuid_config = CFG_UUID(0x04);
static const ble_uuid128_t s_uuid_cmd    = CFG_UUID(0x05);

enum { CHR_INFO, CHR_STATUS, CHR_CONFIG, CHR_CMD };

static char s_name[16];
static uint8_t s_own_addr_type;
static volatile bool s_synced;
static volatile bool s_enabled;          // annonce autorisée (désarmée + délai ou appui long)
static volatile bool s_advertising;
static volatile uint16_t s_conn = BLE_HS_CONN_HANDLE_NONE;
static volatile bool s_notify;           // la page s'est abonnée à l'état
static uint16_t s_status_handle;

// ---------- Formats échangés (petit-boutiste) ----------

// État, notifié à 10 Hz (71 octets)
typedef struct __attribute__((packed)) {
    uint8_t  version;
    uint8_t  flags;            // bit 0 armé, 1 failsafe, 2 robot lié, 3 joystick, 4 ADS1115,
                               // 5 extension d'E/S, 6 télémétrie à jour
    uint16_t ch[ESPNOW_NUM_CHANNELS];
    uint16_t vbat_mv;
    uint8_t  vbat_pct;
    uint8_t  lq;
    int8_t   rssi;
    uint8_t  n_axes;
    int16_t  axis[JOY_MAX_AXES];
    uint32_t joy_buttons;
    uint8_t  hat;
    int16_t  ads[N_ADS_CH];
    uint16_t local_buttons;    // bits button_id_t
} ble_status_t;
_Static_assert(sizeof(ble_status_t) == 71, "format de l'état BLE");

// Configuration (73 octets) : version, 16 x {source, index, drapeaux (bit 0 = inversée)},
// puis 4 x {min, centre, max} de l'ADS1115
#define CONFIG_WIRE_LEN (1 + ESPNOW_NUM_CHANNELS * 3 + CH_N_ADS * 6)

static void config_to_wire(const ch_config_t *c, uint8_t *b)
{
    *b++ = WIRE_VERSION;
    for (int i = 0; i < ESPNOW_NUM_CHANNELS; i++) {
        *b++ = c->map[i].source;
        *b++ = c->map[i].index;
        *b++ = c->map[i].invert ? 1 : 0;
    }
    for (int i = 0; i < CH_N_ADS; i++) {
        int16_t v[3] = {c->ads[i].min, c->ads[i].center, c->ads[i].max};
        for (int k = 0; k < 3; k++) { *b++ = v[k] & 0xFF; *b++ = (uint16_t)v[k] >> 8; }
    }
}

static bool config_from_wire(const uint8_t *b, ch_config_t *c)
{
    if (*b++ != WIRE_VERSION) return false;
    for (int i = 0; i < ESPNOW_NUM_CHANNELS; i++) {
        uint8_t src = *b++, idx = *b++, fl = *b++;
        if (src > CH_SRC_ARM || idx >= 32) return false;
        c->map[i] = (ch_map_t){src, idx, fl & 1};
    }
    for (int i = 0; i < CH_N_ADS; i++) {
        int16_t v[3];
        for (int k = 0; k < 3; k++) { v[k] = (int16_t)(b[0] | (b[1] << 8)); b += 2; }
        if (!(v[0] < v[1] && v[1] < v[2])) return false;
        c->ads[i] = (ads_cal_t){v[0], v[1], v[2]};
    }
    return true;
}

static void build_status(ble_status_t *s)
{
    joy_state_t j;
    local_state_t l;
    espnow_status_t r;
    joy_get(&j);
    local_inputs_get(&l);
    espnow_link_get(&r);

    memset(s, 0, sizeof(*s));
    s->version = WIRE_VERSION;
    if (r.rc_flags & ESPNOW_RC_ARMED)    s->flags |= 1 << 0;
    if (r.rc_flags & ESPNOW_RC_FAILSAFE) s->flags |= 1 << 1;
    if (r.linked)                        s->flags |= 1 << 2;
    if (j.connected)                     s->flags |= 1 << 3;
    if (l.ads_present)                   s->flags |= 1 << 4;
    if (l.exp_present)                   s->flags |= 1 << 5;
    if (r.tlm_valid && r.tlm_age_ms < 1000) s->flags |= 1 << 6;
    memcpy(s->ch, r.ch, sizeof(s->ch));
    s->vbat_mv = r.vbat_mv;
    s->vbat_pct = r.vbat_pct;
    s->lq = r.lq;
    s->rssi = r.rssi;
    if (j.connected) {
        s->n_axes = j.n_axes;
        memcpy(s->axis, j.axis, sizeof(s->axis));
        s->joy_buttons = j.buttons;
        s->hat = j.has_hat ? j.hat : JOY_HAT_CENTER;
    } else {
        s->hat = JOY_HAT_CENTER;
    }
    memcpy(s->ads, l.ads, sizeof(s->ads));
    s->local_buttons = l.buttons;
}

static int build_info(char *buf, size_t n)
{
    joy_state_t j;
    joy_get(&j);
    char name[sizeof(j.name)];
    size_t k = 0;
    for (size_t i = 0; j.connected && j.name[i] && k < sizeof(name) - 1; i++)
        if (j.name[i] >= 0x20 && j.name[i] != '"' && j.name[i] != '\\') name[k++] = j.name[i];
    name[k] = 0;
    return snprintf(buf, n, "{\"board\":\"%s\",\"fw\":\"%s\",\"joy\":\"%s\",\"vid\":%u,\"pid\":%u}",
                    BOARD_NAME, esp_app_get_description()->version, name,
                    j.connected ? j.vid : 0, j.connected ? j.pid : 0);
}

// ---------- GATT ----------

static int chr_access(uint16_t conn, uint16_t attr, struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    int which = (int)(intptr_t)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        if (which == CHR_INFO) {
            char buf[160];
            int len = build_info(buf, sizeof(buf));
            return os_mbuf_append(ctxt->om, buf, len) ? BLE_ATT_ERR_INSUFFICIENT_RES : 0;
        }
        if (which == CHR_STATUS) {
            ble_status_t s;
            build_status(&s);
            return os_mbuf_append(ctxt->om, &s, sizeof(s)) ? BLE_ATT_ERR_INSUFFICIENT_RES : 0;
        }
        if (which == CHR_CONFIG) {
            ch_config_t c;
            uint8_t buf[CONFIG_WIRE_LEN];
            channels_get_config(&c);
            config_to_wire(&c, buf);
            return os_mbuf_append(ctxt->om, buf, sizeof(buf)) ? BLE_ATT_ERR_INSUFFICIENT_RES : 0;
        }
        return BLE_ATT_ERR_UNLIKELY;
    }
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint8_t buf[CONFIG_WIRE_LEN];
        uint16_t len = 0;
        if (OS_MBUF_PKTLEN(ctxt->om) > sizeof(buf)) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        if (ble_hs_mbuf_to_flat(ctxt->om, buf, sizeof(buf), &len) != 0) return BLE_ATT_ERR_UNLIKELY;
        if (channels_armed()) return BLE_ATT_ERR_WRITE_NOT_PERMITTED;   // jamais en vol
        if (which == CHR_CONFIG) {
            ch_config_t c;
            if (len != CONFIG_WIRE_LEN || !config_from_wire(buf, &c)) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            channels_set_config(&c);
            ESP_LOGI(TAG, "Configuration reçue (appliquée, pas encore enregistrée)");
            return 0;
        }
        if (which == CHR_CMD) {
            if (len != 1) return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            ch_config_t c;
            switch (buf[0]) {
            case 1: return channels_save() == ESP_OK ? 0 : BLE_ATT_ERR_UNLIKELY;
            case 2: channels_default_config(&c); channels_set_config(&c); return 0;
            case 3: channels_load(); return 0;
            default: return BLE_ATT_ERR_UNLIKELY;
            }
        }
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static const struct ble_gatt_svc_def s_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_uuid_svc.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {.uuid = &s_uuid_info.u,   .access_cb = chr_access, .arg = (void *)CHR_INFO,
             .flags = BLE_GATT_CHR_F_READ},
            {.uuid = &s_uuid_status.u, .access_cb = chr_access, .arg = (void *)CHR_STATUS,
             .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY, .val_handle = &s_status_handle},
            {.uuid = &s_uuid_config.u, .access_cb = chr_access, .arg = (void *)CHR_CONFIG,
             .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE},
            {.uuid = &s_uuid_cmd.u,    .access_cb = chr_access, .arg = (void *)CHR_CMD,
             .flags = BLE_GATT_CHR_F_WRITE},
            {0},
        },
    },
    {0},
};

// ---------- GAP ----------

static int gap_event(struct ble_gap_event *ev, void *arg);

static void adv_start(void)
{
    if (!s_synced || s_advertising || s_conn != BLE_HS_CONN_HANDLE_NONE) return;

    struct ble_hs_adv_fields f = {0};
    f.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    f.uuids128 = (ble_uuid128_t *)&s_uuid_svc;
    f.num_uuids128 = 1;
    f.uuids128_is_complete = 1;
    if (ble_gap_adv_set_fields(&f) != 0) return;

    struct ble_hs_adv_fields rsp = {0};
    rsp.name = (uint8_t *)s_name;
    rsp.name_len = strlen(s_name);
    rsp.name_is_complete = 1;
    if (ble_gap_adv_rsp_set_fields(&rsp) != 0) return;

    struct ble_gap_adv_params p = {0};
    p.conn_mode = BLE_GAP_CONN_MODE_UND;
    p.disc_mode = BLE_GAP_DISC_MODE_GEN;
    p.itvl_min = 320;      // 200 ms (unités de 0,625 ms) : peu de temps radio pris à ESP-NOW
    p.itvl_max = 400;
    if (ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER, &p, gap_event, NULL) == 0) {
        s_advertising = true;
        ESP_LOGI(TAG, "Annonce « %s »", s_name);
    }
}

static void adv_stop_and_disconnect(void)
{
    if (s_advertising) {
        ble_gap_adv_stop();
        s_advertising = false;
    }
    if (s_conn != BLE_HS_CONN_HANDLE_NONE) ble_gap_terminate(s_conn, BLE_ERR_REM_USER_CONN_TERM);
}

static int gap_event(struct ble_gap_event *ev, void *arg)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        s_advertising = false;
        if (ev->connect.status == 0) {
            s_conn = ev->connect.conn_handle;
            ESP_LOGI(TAG, "Page de configuration connectée");
        } else if (s_enabled) {
            adv_start();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        s_conn = BLE_HS_CONN_HANDLE_NONE;
        s_notify = false;
        ESP_LOGI(TAG, "Déconnexion (raison %d)", ev->disconnect.reason);
        if (s_enabled) adv_start();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        s_advertising = false;
        if (s_enabled) adv_start();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (ev->subscribe.attr_handle == s_status_handle) s_notify = ev->subscribe.cur_notify;
        break;
    case BLE_GAP_EVENT_MTU:
        ESP_LOGI(TAG, "MTU %u", ev->mtu.value);
        break;
    default:
        break;
    }
    return 0;
}

static void on_sync(void)
{
    ble_hs_id_infer_auto(0, &s_own_addr_type);
    s_synced = true;
    if (s_enabled) adv_start();
}

static void on_reset(int reason)
{
    s_synced = false;
    s_advertising = false;
    ESP_LOGW(TAG, "Pile BLE réinitialisée (%d)", reason);
}

static void host_task(void *arg)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

// ---------- Activation : désarmée + délai ou appui long ----------

static void control_task(void *arg)
{
    int64_t disarmed_since = esp_timer_get_time();
    int64_t press_since = 0;
    bool was_enabled = false;
    TickType_t last = xTaskGetTickCount();

    while (true) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(STATUS_PERIOD_MS));
        int64_t now = esp_timer_get_time();
        local_state_t l;
        local_inputs_get(&l);
        bool held = gpio_get_level(PIN_BOOT) == 0 || (l.buttons & (1 << BTN_OK));

        if (channels_armed()) {
            disarmed_since = now;
            press_since = 0;
            s_enabled = false;
        } else {
            if (!held) press_since = 0;
            else if (!press_since) press_since = now;
            if (now - disarmed_since >= (int64_t)BLE_IDLE_MS * 1000 ||
                (press_since && now - press_since >= (int64_t)BLE_LONGPRESS_MS * 1000))
                s_enabled = true;
        }

        if (s_enabled && !was_enabled) adv_start();
        if (!s_enabled && was_enabled) {
            ESP_LOGI(TAG, "Armée : BLE coupé");
            adv_stop_and_disconnect();
        }
        if (s_enabled && !s_advertising && s_conn == BLE_HS_CONN_HANDLE_NONE) adv_start();
        was_enabled = s_enabled;

        if (s_notify && s_conn != BLE_HS_CONN_HANDLE_NONE) {
            ble_status_t s;
            build_status(&s);
            struct os_mbuf *om = ble_hs_mbuf_from_flat(&s, sizeof(s));
            if (om) ble_gatts_notify_custom(s_conn, s_status_handle, om);
        }
    }
}

void ble_config_start(void)
{
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << PIN_BOOT,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io);

    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_BT);
    snprintf(s_name, sizeof(s_name), "MecaRC-%02X%02X", mac[4], mac[5]);

    if (nimble_port_init() != ESP_OK) {
        ESP_LOGE(TAG, "Initialisation NimBLE impossible : pas de configuration BLE");
        return;
    }
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(s_svcs);
    ble_gatts_add_svcs(s_svcs);
    ble_svc_gap_device_name_set(s_name);
    nimble_port_freertos_init(host_task);

    xTaskCreatePinnedToCore(control_task, "ble_ctl", 4096, NULL, 2, NULL, 1);
}

ble_state_t ble_config_state(void)
{
    if (s_conn != BLE_HS_CONN_HANDLE_NONE) return BLE_STATE_CONNECTED;
    return s_advertising ? BLE_STATE_ADVERTISING : BLE_STATE_OFF;
}
