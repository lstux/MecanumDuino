#include "leds.h"
#include "mecanum_wheels.h"

CRGB leds[NBLEDS];

void leds_begin() {
  FastLED.addLeds<NEOPIXEL, RGB_LED_PIN>(leds, NBLEDS);
  return leds_fill(0, 0, 0);
}

void leds_fill(CRGB color) {
  for (int i=0; i<NBLEDS; i++) leds[i] = color;
  FastLED.show();
}

void leds_fill(uint8_t r, uint8_t g, uint8_t b) {
  return leds_fill(CRGB(r, g, b));
}

void leds_set(int index, CRGB color) {
  if (index < 0 || index >= NBLEDS) return;
  leds[index] = color;
  FastLED.show();
}

void leds_set(int index, uint8_t r, uint8_t g, uint8_t b) {
  return leds_set(index, CRGB(r, g, b));
}

void leds_status_indicator(bool linkUp) {
  for (uint8_t i=0; i<NBLEDS; i++) leds[i] = CRGB::Black;
  CRGB vbat_color = CRGB::Red, link_color = CRGB::Red;
  
  float vbat = ((float)analogRead(BATTERY_PIN) / 4095.0) * 3.3 * BATTERY_COEFFICIENT;
  if (vbat >= BATTERY_LOWVOLTAGE) vbat_color = CRGB::Green;
  else if (vbat >= BATTERY_EMPTYVOLTAGE) vbat_color = CRGB::Yellow;
  leds[0] = vbat_color;
  leds[NBLEDS-1] = vbat_color;

  if (linkUp) link_color = CRGB::Blue;
  leds[1] = link_color;
  leds[NBLEDS-2] = link_color;

  FastLED.show();
}

void leds_animation(bool linkUp, uint8_t mode) {
  static uint8_t pos = 2, inc = 1;
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate < 100) return;
  lastUpdate = millis();

  leds_status_indicator(linkUp);

  switch(mode) {
    case LEDS_ANIMATION_OFF:
      break;
    case LEDS_ANIMATION_RAINBOW:
      for (uint8_t i=2; i<NBLEDS-2; i++) leds[i] = CHSV((i * 256 / (NBLEDS - 4) + pos) % 256, 255, 50);
      pos = (pos + 1) % 256;
      break;
    case LEDS_ANIMATION_POLICE:
      for (uint8_t i=2; i<NBLEDS-2; i++) {
        if (((i + pos) / 4) % 2 == 0) leds[i] = CRGB(255, 0, 0);
        else leds[i] = CRGB(0, 0, 255);
      }
      break;
    case LEDS_ANIMATION_K2000:
    default:
       pos += inc;
       if (pos < 3) { pos = 3; inc = 1; }
       else if (pos > NBLEDS-5) { pos = NBLEDS-5; inc = -1; }
       for (uint8_t i=0; i<3; i++) leds[pos+i] = CRGB(255, 0, 0); //red?!..
      break;
  }
  FastLED.show();

  pos += inc;
}
