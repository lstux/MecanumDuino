#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_idf_version.h"
#include "esp_timer.h"
#include "esp_mac.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "nvs_flash.h"
#include "pins.h"
#include "channels.h"
#include "espnow_link.h"

static const char *TAG = "espnow";

#define RC_PERIOD_MS     10        // 100 Hz
#define LINK_LOST_MS     2000      // plus de télémétrie : on oublie le robot et on repasse en broadcast

static const uint8_t BROADCAST[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static espnow_status_t s_st;
static uint32_t s_bind_id;
static int64_t s_tlm_time_us;

// MAC apprise dans le callback de réception, ajoutée comme pair par la tâche d'envoi
static volatile bool s_pending_peer;
static uint8_t s_pending_mac[6];

void espnow_link_get(espnow_status_t *out)
{
    taskENTER_CRITICAL(&s_lock);
    *out = s_st;
    int64_t t = s_tlm_time_us;
    taskEXIT_CRITICAL(&s_lock);
    out->tlm_age_ms = out->tlm_valid ? (uint32_t)((esp_timer_get_time() - t) / 1000) : UINT32_MAX;
}

// ---------- Callbacks (contexte de la tâche Wi-Fi : rester bref) ----------

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void send_cb(const esp_now_send_info_t *info, esp_now_send_status_t status)
#else
static void send_cb(const uint8_t *mac, esp_now_send_status_t status)
#endif
{
    if (status != ESP_NOW_SEND_SUCCESS) {
        taskENTER_CRITICAL(&s_lock);
        s_st.send_fail++;
        taskEXIT_CRITICAL(&s_lock);
    }
}

static void recv_cb(const esp_now_recv_info_t *info, const uint8_t *data, int len)
{
    if (len <= 0 || espnow_check(data, (size_t)len, s_bind_id) != ESPNOW_TYPE_TLM) return;

    espnow_tlm_t t;
    memcpy(&t, data, sizeof(t));

    taskENTER_CRITICAL(&s_lock);
    s_st.tlm_valid = true;
    s_st.vbat_mv = t.vbat_mv;
    s_st.vbat_pct = t.vbat_pct;
    s_st.robot_flags = t.flags;
    s_st.lq = t.lq;
    s_st.rssi = info->rx_ctrl ? (int8_t)info->rx_ctrl->rssi : 0;
    s_tlm_time_us = esp_timer_get_time();
    bool known = s_st.linked && memcmp(s_st.peer, info->src_addr, 6) == 0;
    taskEXIT_CRITICAL(&s_lock);

    if (!known && !s_pending_peer) {
        memcpy(s_pending_mac, info->src_addr, 6);
        s_pending_peer = true;
    }
}

// ---------- Tâche d'envoi ----------

static esp_err_t add_peer(const uint8_t mac[6])
{
    if (esp_now_is_peer_exist(mac)) return ESP_OK;
    esp_now_peer_info_t p = {
        .channel = ESPNOW_CHANNEL,
        .ifidx = WIFI_IF_STA,
        .encrypt = false,
    };
    memcpy(p.peer_addr, mac, 6);
    return esp_now_add_peer(&p);
}

static void link_task(void *arg)
{
    uint16_t seq = 0;
    uint16_t ch[ESPNOW_NUM_CHANNELS];
    espnow_rc_t pkt;
    TickType_t last = xTaskGetTickCount();

    while (true) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(RC_PERIOD_MS));

        // Nouveau robot détecté par sa télémétrie : passage en unicast
        if (s_pending_peer) {
            uint8_t mac[6];
            memcpy(mac, s_pending_mac, 6);
            uint8_t old[6];
            bool had = false;
            taskENTER_CRITICAL(&s_lock);
            if (s_st.linked) { memcpy(old, s_st.peer, 6); had = true; }
            taskEXIT_CRITICAL(&s_lock);
            if (had) esp_now_del_peer(old);
            if (add_peer(mac) == ESP_OK) {
                taskENTER_CRITICAL(&s_lock);
                memcpy(s_st.peer, mac, 6);
                s_st.linked = true;
                taskEXIT_CRITICAL(&s_lock);
                ESP_LOGI(TAG, "Robot trouvé : " MACSTR ", envoi en unicast", MAC2STR(mac));
            }
            s_pending_peer = false;
        }

        // Robot muet depuis trop longtemps : retour au broadcast
        espnow_status_t st;
        espnow_link_get(&st);
        if (st.linked && st.tlm_age_ms > LINK_LOST_MS) {
            esp_now_del_peer(st.peer);
            taskENTER_CRITICAL(&s_lock);
            s_st.linked = false;
            taskEXIT_CRITICAL(&s_lock);
            channels_disarm();     // pas de réarmement surprise au retour du lien
            ESP_LOGW(TAG, "Plus de télémétrie : retour en broadcast");
        }

        uint8_t flags = channels_update(ch);
        espnow_build_rc(&pkt, s_bind_id, seq++, ch, flags);
        const uint8_t *dest = st.linked ? st.peer : BROADCAST;
        esp_err_t err = esp_now_send(dest, (const uint8_t *)&pkt, sizeof(pkt));

        taskENTER_CRITICAL(&s_lock);
        memcpy(s_st.ch, ch, sizeof(ch));
        s_st.rc_flags = flags;
        if (err == ESP_OK) s_st.sent++;
        else s_st.send_fail++;
        taskEXIT_CRITICAL(&s_lock);
    }
}

void espnow_link_start(void)
{
    s_bind_id = espnow_bind_id(ESPNOW_BIND_PHRASE);

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));          // pas de mise en veille : latence minimale
    ESP_ERROR_CHECK(esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE));

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(send_cb));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(recv_cb));
    ESP_ERROR_CHECK(add_peer(BROADCAST));

    uint8_t mac[6];
    esp_wifi_get_mac(WIFI_IF_STA, mac);
    ESP_LOGI(TAG, "ESP-NOW prêt : canal %d, bind_id %08lX, MAC " MACSTR,
             ESPNOW_CHANNEL, (unsigned long)s_bind_id, MAC2STR(mac));

    xTaskCreatePinnedToCore(link_task, "espnow", 4096, NULL, 7, NULL, 1);
}
