#pragma once
#include <Arduino.h>

// Journal en mémoire : copie de tout ce qui part sur le port série (log_x d'Arduino et ESP_LOG
// d'ESP-IDF) dans un tampon circulaire, lisible depuis l'interface web.
namespace LogBuf {
void begin();  // après Serial.begin()

// Copie dans `out` le texte écrit depuis la position `since` (au plus `max` octets).
// Renvoie la nouvelle position ; `truncated` vaut true si une partie a été écrasée entre-temps.
uint32_t read(uint32_t since, String &out, bool &truncated, size_t max = 8192);
uint32_t position();
const char *resetReason();
}  // namespace LogBuf
