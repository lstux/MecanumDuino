// Télécommande multiprotocole :
// joystick USB (USB hôte) + entrées locales -> 16 voies -> ESP-NOW, affichage sur OLED SH1106,
// configuration en BLE quand elle est désarmée.
#include "esp_log.h"
#include "driver/i2c_master.h"
#include "pins.h"
#include "oled.h"
#include "joystick.h"
#include "local_inputs.h"
#include "ui.h"
#include "espnow_link.h"
#include "channels.h"
#include "ble_config.h"
#include "nvs_flash.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "Carte : %s", BOARD_NAME);

    // NVS (configuration des voies, Wi-Fi, BLE)
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    channels_load();

    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = PIN_I2C_SDA,
        .scl_io_num = PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,   // les modules OLED ont souvent déjà des pull-up
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &bus));

    if (oled_init(bus) != ESP_OK) ESP_LOGE(TAG, "Écran absent : on continue sans");
    oled_text(0, 0, "Telecommande");
    oled_text(0, 12, "Demarrage...");
    oled_flush();

    local_inputs_start(bus);
    joy_usb_start();
    espnow_link_start();
    ble_config_start();
    ui_start();
}
