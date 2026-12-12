#include <string.h>
#include "esp_log.h"
#include "oled.h"
#include "pins.h"
#include "font5x7.h"

static const char *TAG = "oled";

static i2c_master_dev_handle_t s_dev;
static uint8_t s_fb[OLED_W * OLED_H / 8];     // 8 pages de 128 octets, bit 0 en haut
static bool s_ok;

#if OLED_IS_SH1106
#define COL_OFFSET 2      // la RAM du SH1106 fait 132 colonnes, l'écran 128 est centré
#else
#define COL_OFFSET 0
#endif

static esp_err_t cmds(const uint8_t *c, size_t n)
{
    uint8_t buf[32];
    buf[0] = 0x00;                            // octet de contrôle : commandes
    memcpy(buf + 1, c, n);
    return i2c_master_transmit(s_dev, buf, n + 1, 50);
}

esp_err_t oled_init(i2c_master_bus_handle_t bus)
{
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_I2C_ADDR,
        .scl_speed_hz = I2C_FREQ_HZ,
    };
    esp_err_t err = i2c_master_bus_add_device(bus, &cfg, &s_dev);
    if (err != ESP_OK) return err;

    static const uint8_t init[] = {
        0xAE,             // écran éteint
        0xD5, 0x80,       // horloge
        0xA8, 0x3F,       // multiplex 64 lignes
        0xD3, 0x00,       // décalage vertical
        0x40,             // ligne de départ 0
#if OLED_IS_SH1106
        0xAD, 0x8B,       // convertisseur DC-DC interne
#else
        0x8D, 0x14,       // pompe de charge (SSD1306)
        0x20, 0x02,       // adressage par page
#endif
#if OLED_ROTATE_180
        0xA0,             // colonnes dans l'ordre : écran monté tête en bas
        0xC0,             // balayage COM normal
#else
        0xA1,             // colonnes inversées
        0xC8,             // balayage COM inversé
#endif
        0xDA, 0x12,       // configuration des broches COM
        0x81, 0xCF,       // contraste
        0xD9, 0xF1,       // précharge
        0xDB, 0x40,       // VCOMH
        0xA4,             // affiche la RAM
        0xA6,             // normal (non inversé)
    };
    err = cmds(init, sizeof(init));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Pas de réponse de l'écran en 0x%02X", OLED_I2C_ADDR);
        return err;
    }
    s_ok = true;
    oled_clear();
    oled_flush();
    static const uint8_t on[] = {0xAF};
    return cmds(on, 1);
}

void oled_flush(void)
{
    if (!s_ok) return;
    uint8_t buf[1 + OLED_W];
    for (int p = 0; p < 8; p++) {
        const uint8_t addr[] = {0xB0 | p, 0x00 | (COL_OFFSET & 0x0F), 0x10 | (COL_OFFSET >> 4)};
        if (cmds(addr, sizeof(addr)) != ESP_OK) return;
        buf[0] = 0x40;                        // octet de contrôle : données
        memcpy(buf + 1, &s_fb[p * OLED_W], OLED_W);
        if (i2c_master_transmit(s_dev, buf, sizeof(buf), 50) != ESP_OK) return;
    }
}

void oled_clear(void) { memset(s_fb, 0, sizeof(s_fb)); }

void oled_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H) return;
    uint8_t *b = &s_fb[(y >> 3) * OLED_W + x];
    if (on) *b |= 1 << (y & 7);
    else    *b &= ~(1 << (y & 7));
}

void oled_hline(int x, int y, int w) { for (int i = 0; i < w; i++) oled_pixel(x + i, y, true); }
void oled_vline(int x, int y, int h) { for (int i = 0; i < h; i++) oled_pixel(x, y + i, true); }

void oled_rect(int x, int y, int w, int h)
{
    oled_hline(x, y, w);
    oled_hline(x, y + h - 1, w);
    oled_vline(x, y, h);
    oled_vline(x + w - 1, y, h);
}

void oled_fill(int x, int y, int w, int h, bool on)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) oled_pixel(x + i, y + j, on);
}

static void draw_text(int x, int y, const char *s, bool inv)
{
    for (; *s; s++, x += 6) {
        unsigned char c = (unsigned char)*s;
        if (c < FONT5X7_FIRST || c > FONT5X7_LAST) c = '?';
        const uint8_t *g = font5x7[c - FONT5X7_FIRST];
        for (int col = 0; col < 6; col++) {
            uint8_t bits = col < 5 ? g[col] : 0;
            for (int row = 0; row < 8; row++) {
                bool on = bits & (1 << row);
                if (inv) oled_pixel(x + col, y + row, !on);
                else if (on) oled_pixel(x + col, y + row, true);
            }
        }
    }
}

void oled_text(int x, int y, const char *s)     { draw_text(x, y, s, false); }
void oled_text_inv(int x, int y, const char *s) { draw_text(x, y, s, true); }
