#pragma once

#include "pins_config.h"
#include "config.h"
#include <Arduino.h>
#include <FastLED.h>

#define LEDS_ANIMATION_OFF     0
#define LEDS_ANIMATION_K2000   1
#define LEDS_ANIMATION_RAINBOW 2
#define LEDS_ANIMATION_POLICE  3

void leds_begin();
void leds_fill(CRGB color);
void leds_fill(uint8_t r, uint8_t g, uint8_t b);
void leds_set(int index, CRGB color);
void leds_set(int index, uint8_t r, uint8_t g, uint8_t b);
void leds_status_indicator(bool linkUp=false);
void leds_animation(bool linkUp=false, uint8_t mode=LEDS_ANIMATION_K2000);
