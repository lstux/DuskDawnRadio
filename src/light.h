#pragma once
#include <Arduino.h>

// Bandeau WS2812B. Étape 1 : lampe d'ambiance (couleur + intensité, transitions douces).
// L'aurore et le crépuscule arriveront à l'étape 3.
namespace Light {
void begin();
void loop();
void setLamp(bool on, uint32_t rgb, uint8_t level);  // level 0-255, relatif à config.ledBrightness
void toggle();
bool isOn();
uint32_t color();
uint8_t level();
}  // namespace Light
