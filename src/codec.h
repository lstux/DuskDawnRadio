#pragma once
#include <Arduino.h>

// Codec de l'ESP32-A1S, détecté au démarrage : ES8388 ou AC101 selon la série du module.
// Séquences d'initialisation reprises des exemples ES8388 et AC101 d'ESP32-audioI2S (GPL-3.0).
// Le volume se règle côté décodeur (Audio::setVolume) ; le codec reste à un niveau fixe.
namespace Codec {
enum class Chip { None, ES8388, AC101 };
bool begin();             // false si le codec ne répond pas
bool present();
Chip chip();
const char *name();
int lrckPin();  // broches I2S, qui diffèrent entre les deux séries
int doutPin();
void mute(bool m);
void setOutputLevel(uint8_t pct);
void setSampleRate(uint32_t hz);  // AC101 : fréquence du flux décodé (filtres du DAC)  // gain des sorties OUT1/OUT2 (0-100), 100 = 0 dB
}  // namespace Codec
