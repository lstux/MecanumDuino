// Joystick USB : pile USB hôte de l'ESP32-S3 + pilote HID (espressif/usb_host_hid).
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_intr_alloc.h"
#include "usb/usb_host.h"
#include "usb/hid_host.h"
#include "joystick.h"
#include "hid_parser.h"

static const char *TAG = "joy";

// Mettre à 1 pour voir chaque rapport brut dans la console (aide au décodage)
#define JOY_LOG_RAW_REPORTS 0

typedef struct {
    hid_host_device_handle_t handle;
    hid_host_driver_event_t event;
} joy_evt_t;

static QueueHandle_t s_evt_queue;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static joy_state_t s_state;
static hid_layout_t s_layout;
static hid_host_device_handle_t s_active;   // interface HID retenue

void joy_get(joy_state_t *out)
{
    taskENTER_CRITICAL(&s_lock);
    *out = s_state;
    taskEXIT_CRITICAL(&s_lock);
}

const char *joy_axis_name(uint8_t usage)
{
    static const char *names[] = {"X", "Y", "Z", "Rx", "Ry", "Rz", "Sl", "Dl", "Wh"};
    if (usage >= 0x30 && usage <= 0x38) return names[usage - 0x30];
    return "?";
}

static void log_descriptor(const uint8_t *d, size_t len)
{
    char line[3 * 16 + 1];
    ESP_LOGI(TAG, "Descripteur de rapport (%u octets) :", (unsigned)len);
    for (size_t i = 0; i < len; i += 16) {
        size_t n = 0;
        for (size_t j = i; j < len && j < i + 16; j++) n += sprintf(line + n, "%02X ", d[j]);
        ESP_LOGI(TAG, "  %s", line);
    }
}

// Appelé par la tâche de fond du pilote HID
static void iface_cb(hid_host_device_handle_t h, const hid_host_interface_event_t event, void *arg)
{
    switch (event) {
    case HID_HOST_INTERFACE_EVENT_INPUT_REPORT: {
        if (h != s_active) return;
        uint8_t data[64];
        size_t len = 0;
        if (hid_host_device_get_raw_input_report_data(h, data, sizeof(data), &len) != ESP_OK) return;
#if JOY_LOG_RAW_REPORTS
        ESP_LOG_BUFFER_HEX(TAG, data, len);
#endif
        taskENTER_CRITICAL(&s_lock);
        hid_decode_report(&s_layout, data, len, &s_state);
        s_state.reports++;
        taskEXIT_CRITICAL(&s_lock);
        break;
    }
    case HID_HOST_INTERFACE_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "Joystick débranché");
        if (h == s_active) {
            s_active = NULL;
            taskENTER_CRITICAL(&s_lock);
            memset(&s_state, 0, sizeof(s_state));
            s_state.hat = JOY_HAT_CENTER;
            taskEXIT_CRITICAL(&s_lock);
        }
        hid_host_device_close(h);
        break;
    case HID_HOST_INTERFACE_EVENT_TRANSFER_ERROR:
        ESP_LOGW(TAG, "Erreur de transfert");
        break;
    default:
        break;
    }
}

// Le callback du pilote ne doit pas ouvrir le périphérique lui-même :
// on passe par une file traitée dans joy_task.
static void driver_cb(hid_host_device_handle_t h, const hid_host_driver_event_t event, void *arg)
{
    joy_evt_t e = {.handle = h, .event = event};
    xQueueSend(s_evt_queue, &e, 0);
}

static void handle_connect(hid_host_device_handle_t h)
{
    hid_host_dev_params_t params;
    hid_host_device_get_params(h, &params);
    ESP_LOGI(TAG, "Interface HID %u connectée (sous-classe %u, protocole %u)",
             params.iface_num, params.sub_class, params.proto);

    // Clavier ou souris « boot », ou un joystick est déjà actif : on ignore
    if (s_active != NULL || params.proto != HID_PROTOCOL_NONE) {
        ESP_LOGI(TAG, "Interface ignorée");
        return;
    }

    const hid_host_device_config_t cfg = {.callback = iface_cb, .callback_arg = NULL};
    if (hid_host_device_open(h, &cfg) != ESP_OK) {
        ESP_LOGE(TAG, "Ouverture impossible");
        return;
    }

    size_t dlen = 0;
    const uint8_t *desc = hid_host_get_report_descriptor(h, &dlen);
    hid_layout_t lay;
    if (desc == NULL || !hid_parse_descriptor(desc, dlen, &lay)) {
        ESP_LOGW(TAG, "Pas d'axe ni de bouton reconnu sur cette interface");
        if (desc) log_descriptor(desc, dlen);
        hid_host_device_close(h);
        return;
    }
    log_descriptor(desc, dlen);

    hid_host_dev_info_t info;
    char name[sizeof(s_state.name)] = "";
    uint16_t vid = 0, pid = 0;
    if (hid_host_get_device_info(h, &info) == ESP_OK) {
        vid = info.VID;
        pid = info.PID;
        size_t k = 0;
        for (; k < sizeof(name) - 1 && info.iProduct[k]; k++)
            name[k] = (info.iProduct[k] < 0x80) ? (char)info.iProduct[k] : '?';
        name[k] = 0;
    }

    ESP_LOGI(TAG, "Joystick %04X:%04X « %s » : %u axe(s), %u bouton(s), chapeau : %s, Report ID : %s",
             vid, pid, name, lay.n_axes, lay.n_buttons, lay.has_hat ? "oui" : "non",
             lay.uses_report_id ? "oui" : "non");
    for (int i = 0; i < lay.n_fields; i++) {
        const hid_field_t *f = &lay.fields[i];
        if (f->kind == HID_FIELD_BUTTON) continue;
        ESP_LOGI(TAG, "  %s : rapport %u, bit %u, %u bits, %ld..%ld",
                 f->kind == HID_FIELD_HAT ? "chapeau" : joy_axis_name(lay.axis_usage[f->index]),
                 f->report_id, f->bit_offset, f->bit_size, (long)f->lmin, (long)f->lmax);
    }

    taskENTER_CRITICAL(&s_lock);
    s_layout = lay;
    memset(&s_state, 0, sizeof(s_state));
    s_state.connected = true;
    s_state.vid = vid;
    s_state.pid = pid;
    memcpy(s_state.name, name, sizeof(name));
    s_state.n_axes = lay.n_axes;
    memcpy(s_state.axis_usage, lay.axis_usage, sizeof(lay.axis_usage));
    s_state.n_buttons = lay.n_buttons;
    s_state.has_hat = lay.has_hat;
    s_state.hat = JOY_HAT_CENTER;
    taskEXIT_CRITICAL(&s_lock);

    s_active = h;
    hid_host_device_start(h);
}

static void usb_lib_task(void *arg)
{
    const usb_host_config_t cfg = {
        .skip_phy_setup = false,
        .intr_flags = ESP_INTR_FLAG_LEVEL1,
    };
    ESP_ERROR_CHECK(usb_host_install(&cfg));
    xTaskNotifyGive((TaskHandle_t)arg);

    while (true) {
        uint32_t flags;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
        if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) usb_host_device_free_all();
    }
}

static void joy_task(void *arg)
{
    joy_evt_t e;
    while (true) {
        if (xQueueReceive(s_evt_queue, &e, portMAX_DELAY) == pdTRUE
            && e.event == HID_HOST_DRIVER_EVENT_CONNECTED) {
            handle_connect(e.handle);
        }
    }
}

void joy_usb_start(void)
{
    s_state.hat = JOY_HAT_CENTER;
    s_evt_queue = xQueueCreate(8, sizeof(joy_evt_t));

    xTaskCreatePinnedToCore(usb_lib_task, "usb_lib", 4096, xTaskGetCurrentTaskHandle(), 10, NULL, 0);
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));

    const hid_host_driver_config_t cfg = {
        .create_background_task = true,
        .task_priority = 5,
        .stack_size = 4096,
        .callback = driver_cb,
        .callback_arg = NULL,
    };
    ESP_ERROR_CHECK(hid_host_install(&cfg));

    xTaskCreatePinnedToCore(joy_task, "joy", 4096, NULL, 4, NULL, 0);
    ESP_LOGI(TAG, "USB hôte prêt, en attente d'un joystick");
}
