// Écran OLED 128x64 I2C (SH1106 ou SSD1306) avec tampon en RAM.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "driver/i2c_master.h"

#define OLED_W 128
#define OLED_H 64

esp_err_t oled_init(i2c_master_bus_handle_t bus);
void oled_flush(void);                 // envoie le tampon à l'écran

void oled_clear(void);
void oled_pixel(int x, int y, bool on);
void oled_hline(int x, int y, int w);
void oled_vline(int x, int y, int h);
void oled_rect(int x, int y, int w, int h);        // contour
void oled_fill(int x, int y, int w, int h, bool on);
void oled_text(int x, int y, const char *s);       // police 5x7, 6 px par caractère
void oled_text_inv(int x, int y, const char *s);   // texte en négatif (sélection)
