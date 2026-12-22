#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Mise à jour sans câble : le firmware est téléchargé (ou envoyé depuis le navigateur) dans
// /update.bin sur la carte SD, puis la carte redémarre sur le programme « updater » qui l'installe.
namespace Ota {
bool supported();              // partition « updater » présente (sinon : un flash USB est nécessaire)
void check();                  // compare avec la version publiée (en tâche de fond)
bool install();                // télécharge la version publiée puis l'installe
void statusJson(JsonObject o);
String localVersion();

// Envoi manuel d'un .bin depuis le navigateur (appelé par le serveur web, morceau par morceau).
bool uploadChunk(size_t index, const uint8_t *data, size_t len, bool final, String &error);
void rebootToUpdater();
}  // namespace Ota
