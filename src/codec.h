#pragma once
#include <Arduino.h>

// Codec ES8388 de l'ESP32-A1S, piloté par l'I2C interne (Wire, GPIO33/32).
// Séquence d'initialisation reprise de l'exemple ES8388 d'ESP32-audioI2S (GPL-3.0).
// Le volume se règle côté décodeur (Audio::setVolume) ; le codec reste à un niveau fixe.
namespace Codec {
bool begin();             // false si le codec ne répond pas
bool present();
void mute(bool m);
void setOutputLevel(uint8_t pct);  // gain des sorties OUT1/OUT2 (0-100), 100 = 0 dB
}  // namespace Codec
