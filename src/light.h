#pragma once
#include <Arduino.h>

// Bandeau WS2812B : lampe d'ambiance (couleur + intensité, transitions douces)
// et « scènes » pilotées par le réveil (aurore, crépuscule) qui passent par-dessus la lampe.
namespace Light {
void begin();
void loop();
void setLamp(bool on, uint32_t rgb, uint8_t level);  // level 0-255, relatif à config.ledBrightness
void toggle();
bool isOn();
uint32_t color();
uint8_t level();

// Scènes : couleur imposée (intensité comprise) tant que la scène est active.
void setScene(uint32_t rgb);
void clearScene();
bool sceneActive();
uint32_t shownColor();             // couleur réellement affichée
uint32_t sunriseColor(float p);    // p de 0 (nuit) à 1 (plein jour)
}  // namespace Light
