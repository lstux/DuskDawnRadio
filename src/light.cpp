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

static bool scene = false;
static CRGB sceneColor = CRGB::Black;

static void updateTarget() {
  if (scene) {
    target = sceneColor;
    return;
  }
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
  scene = false;  // toucher à la lampe reprend la main sur une scène
  lampOn = on;
  lampColor = CRGB(rgb);
  lampLevel = lvl;
  updateTarget();
}

void toggle() {
  lampOn = scene ? false : !lampOn;
  scene = false;
  updateTarget();
}

bool isOn() { return scene || lampOn; }
uint32_t color() { return ((uint32_t)lampColor.r << 16) | ((uint32_t)lampColor.g << 8) | lampColor.b; }
uint8_t level() { return lampLevel; }

static uint32_t pack(const CRGB &c) { return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b; }

void setScene(uint32_t rgb) {
  scene = true;
  sceneColor = CRGB(rgb);
  updateTarget();
}

void clearScene() {
  scene = false;
  updateTarget();
}

bool sceneActive() { return scene; }
uint32_t shownColor() { return pack(shown); }

// Aurore : nuit, rouge sombre, orangé, ambre puis blanc chaud. Couleurs « pleine intensité »
// interpolées linéairement : la montée de luminosité est dans les couleurs elles-mêmes.
uint32_t sunriseColor(float p) {
  struct Stop {
    float p;
    uint8_t r, g, b;
  };
  static const Stop stops[] = {
      {0.00f, 0, 0, 0},       {0.12f, 24, 1, 0},     {0.30f, 90, 12, 0},   {0.50f, 170, 50, 2},
      {0.70f, 235, 110, 18},  {0.85f, 255, 150, 50}, {1.00f, 255, 185, 105},
  };
  p = constrain(p, 0.0f, 1.0f);
  for (size_t i = 1; i < sizeof(stops) / sizeof(stops[0]); i++) {
    if (p <= stops[i].p) {
      const Stop &a = stops[i - 1], &b = stops[i];
      float t = (p - a.p) / (b.p - a.p);
      auto mix = [t](uint8_t x, uint8_t y) { return (uint8_t)(x + (y - x) * t + 0.5f); };
      return ((uint32_t)mix(a.r, b.r) << 16) | ((uint32_t)mix(a.g, b.g) << 8) | mix(a.b, b.b);
    }
  }
  return 0xFFB969;
}

}  // namespace Light
