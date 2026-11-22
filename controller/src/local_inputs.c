#include "freertos/FreeRTOS.h"
#include <string.h>
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "local_inputs.h"
#include "pins.h"

static const char *TAG = "inputs";

#define SCAN_PERIOD_MS   2
#define DEBOUNCE_SCANS   5      // 10 ms stables

static const gpio_num_t s_btn_pins[BTN_COUNT] = {
    PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_LEFT, PIN_BTN_RIGHT, PIN_BTN_OK,
    PIN_AUX1, PIN_AUX2, PIN_AUX3, PIN_AUX4,
};
static const int s_pot_pins[N_POTS] = {PIN_POT1, PIN_POT2};

static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static local_state_t s_state;
static QueueHandle_t s_press_queue;

static adc_oneshot_unit_handle_t s_adc;
static adc_channel_t s_pot_ch[N_POTS];
static i2c_master_dev_handle_t s_ads;

// ---------- ADS1115 ----------

static esp_err_t ads_start(int ch)
{
    // OS=1 (démarrer), MUX=1xx (AINx contre GND), PGA=001 (±4,096 V), MODE=1 (coup par coup)
    // DR=111 (860 éch./s), comparateur désactivé
    uint8_t buf[3] = {0x01, (uint8_t)(0x80 | ((4 + ch) << 4) | (1 << 1) | 1), 0xE3};
    return i2c_master_transmit(s_ads, buf, sizeof(buf), 10);
}

static esp_err_t ads_read(int16_t *val)
{
    uint8_t reg = 0x00, rx[2];
    esp_err_t err = i2c_master_transmit_receive(s_ads, &reg, 1, rx, 2, 10);
    if (err == ESP_OK) *val = (int16_t)((rx[0] << 8) | rx[1]);
    return err;
}

// ---------- Tâche de scrutation ----------

static void inputs_task(void *arg)
{
    uint8_t stable_cnt[BTN_COUNT] = {0};
    uint16_t stable = 0;
    uint32_t pot_filt[N_POTS] = {0};
    int ads_ch = 0;
    TickType_t last = xTaskGetTickCount();

    if (s_ads) ads_start(0);

    while (true) {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(SCAN_PERIOD_MS) ? pdMS_TO_TICKS(SCAN_PERIOD_MS) : 1);

        // Boutons : actifs à l'état bas, anti-rebond par comptage
        for (int i = 0; i < BTN_COUNT; i++) {
            bool raw = gpio_get_level(s_btn_pins[i]) == 0;
            bool cur = stable & (1 << i);
            if (raw != cur) {
                if (++stable_cnt[i] >= DEBOUNCE_SCANS) {
                    stable ^= 1 << i;
                    stable_cnt[i] = 0;
                    if (raw) {
                        uint8_t id = i;
                        taskENTER_CRITICAL(&s_lock);
                        s_state.presses[i]++;
                        taskEXIT_CRITICAL(&s_lock);
                        xQueueSend(s_press_queue, &id, 0);
                    }
                }
            } else {
                stable_cnt[i] = 0;
            }
        }

        // Potentiomètres : filtre passe-bas simple (1/8)
        int raw;
        for (int i = 0; i < N_POTS; i++) {
            if (adc_oneshot_read(s_adc, s_pot_ch[i], &raw) == ESP_OK) {
                if (pot_filt[i] == 0) pot_filt[i] = raw << 3;
                pot_filt[i] = pot_filt[i] - (pot_filt[i] >> 3) + raw;
            }
        }

        // ADS1115 : une voie toutes les 2 ms (la conversion dure ~1,2 ms à 860 éch./s)
        int16_t ads_val = 0;
        bool ads_ok = false;
        if (s_ads) {
            ads_ok = ads_read(&ads_val) == ESP_OK;
            ads_ch = (ads_ch + 1) % N_ADS_CH;
            ads_start(ads_ch);
        }

        taskENTER_CRITICAL(&s_lock);
        s_state.buttons = stable;
        for (int i = 0; i < N_POTS; i++) s_state.pot[i] = pot_filt[i] >> 3;   // filtre x8 -> 0..4095
        if (ads_ok) s_state.ads[(ads_ch + N_ADS_CH - 1) % N_ADS_CH] = ads_val;
        taskEXIT_CRITICAL(&s_lock);
    }
}

void local_inputs_start(i2c_master_bus_handle_t bus)
{
    s_press_queue = xQueueCreate(16, sizeof(uint8_t));

    uint64_t mask = 0;
    for (int i = 0; i < BTN_COUNT; i++) mask |= 1ULL << s_btn_pins[i];
    gpio_config_t io = {
        .pin_bit_mask = mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));

    adc_oneshot_unit_init_cfg_t ucfg = {.unit_id = ADC_UNIT_1};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&ucfg, &s_adc));
    adc_oneshot_chan_cfg_t ccfg = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    for (int i = 0; i < N_POTS; i++) {
        adc_unit_t unit;
        ESP_ERROR_CHECK(adc_oneshot_io_to_channel(s_pot_pins[i], &unit, &s_pot_ch[i]));
        ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, s_pot_ch[i], &ccfg));
    }

    if (i2c_master_probe(bus, ADS1115_I2C_ADDR, 50) == ESP_OK) {
        i2c_device_config_t dcfg = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = ADS1115_I2C_ADDR,
            .scl_speed_hz = I2C_FREQ_HZ,
        };
        if (i2c_master_bus_add_device(bus, &dcfg, &s_ads) == ESP_OK) {
            s_state.ads_present = true;
            ESP_LOGI(TAG, "ADS1115 détecté en 0x%02X", ADS1115_I2C_ADDR);
        }
    } else {
        ESP_LOGI(TAG, "Pas d'ADS1115 en 0x%02X", ADS1115_I2C_ADDR);
    }

    // Cœur 1 : celui de l'interface et, plus tard, des sorties radio
    xTaskCreatePinnedToCore(inputs_task, "inputs", 3072, NULL, 6, NULL, 1);
}

void local_inputs_get(local_state_t *out)
{
    taskENTER_CRITICAL(&s_lock);
    *out = s_state;
    taskEXIT_CRITICAL(&s_lock);
}

bool local_inputs_wait_press(button_id_t *btn, TickType_t timeout)
{
    uint8_t id;
    if (xQueueReceive(s_press_queue, &id, timeout) != pdTRUE) return false;
    *btn = (button_id_t)id;
    return true;
}
