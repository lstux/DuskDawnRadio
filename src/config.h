#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>

struct Station {
  String name;
  String url;
};

struct AppConfig {
  // Réseau
  String hostname = "radio-reveil";
  String wifiSsid;
  String wifiPass;
  String apPass = "radioreveil";  // 8 caractères minimum, vide = point d'accès ouvert

  // Heure (règle POSIX, par défaut Paris avec heure d'été)
  String tz = "CET-1CEST,M3.5.0,M10.5.0/3";
  String ntpServer = "pool.ntp.org";

  // LEDs
  uint16_t ledCount = 16;
  uint8_t ledBrightness = 128;  // luminosité maximale globale

  // Audio (utilisé à l'étape 2)
  uint8_t volume = 40;  // 0-100
  std::vector<Station> stations;
};

extern AppConfig config;

namespace Config {
void begin();           // monte LittleFS et charge /config.json
bool save();            // écrit /config.json
void loadDefaults();
void toJson(JsonDocument &doc, bool withSecrets);
// Applique les champs présents dans `obj` ; renvoie true si un redémarrage est nécessaire.
bool fromJson(JsonVariantConst obj);
}  // namespace Config
