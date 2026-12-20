#include "light.h"

#include <FastLED.h>

#include "config.h"
#include "pins.h"

namespace Light {

static CRGB *leds = nullptr;
static uint16_t count = 0;

static bool lampOn = false;
static CRGB lampColor = CRGB(255, 147, 41);  // blanc chaud (~2700 K)
static uint8_t lampLevel = 160;

// Transition douce : on interpole la couleur affichée vers la cible.
static CRGB shown = CRGB::Black;
static CRGB target = CRGB::Black;
static uint32_t lastStep = 0;

static void updateTarget() {
  target = lampOn ? lampColor : CRGB::Black;
  target.nscale8_video(lampLevel);
}

void begin() {
  count = constrain(config.ledCount, 1, LEDS_MAX);
  leds = new CRGB[count];
  FastLED.addLeds<WS2812B, PIN_LEDS, GRB>(leds, count);
  FastLED.setCorrection(TypicalLEDStrip);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 2000);  // à ajuster selon l'alimentation
  FastLED.setBrightness(config.ledBrightness);
  fill_solid(leds, count, CRGB::Black);
  FastLED.show();
  log_i("%u LEDs sur IO%d", count, PIN_LEDS);
}

void loop() {
  if (millis() - lastStep < 20) return;  // 50 images/s
  lastStep = millis();
  FastLED.setBrightness(config.ledBrightness);
  if (shown == target) return;
  for (int i = 0; i < 3; i++) {
    int d = (int)target.raw[i] - (int)shown.raw[i];
    int step = d / 12;  // fondu exponentiel, ~0,5 s
    if (step == 0) step = (d > 0) - (d < 0);
    shown.raw[i] += step;
  }
  fill_solid(leds, count, shown);
  FastLED.show();
}

void setLamp(bool on, uint32_t rgb, uint8_t lvl) {
  lampOn = on;
  lampColor = CRGB(rgb);
  lampLevel = lvl;
  updateTarget();
}

void toggle() {
  lampOn = !lampOn;
  updateTarget();
}

bool isOn() { return lampOn; }
uint32_t color() { return ((uint32_t)lampColor.r << 16) | ((uint32_t)lampColor.g << 8) | lampColor.b; }
uint8_t level() { return lampLevel; }

}  // namespace Light
