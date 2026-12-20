#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <mutex>
#include <vector>

struct Station {
  String name;
  String url;
};

struct Podcast {
  String name;
  String url;  // flux RSS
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

  // Audio
  uint8_t volume = 30;       // 0-100
  int16_t lastStation = 0;   // reprise au démarrage / par la touche lecture
  std::vector<Station> stations;
  std::vector<Podcast> podcasts;
};

extern AppConfig config;
// Protège `config` : l'interface web, le lecteur audio et la boucle principale tournent dans des tâches différentes.
extern std::recursive_mutex configMutex;

namespace Config {
void begin();           // monte LittleFS et charge /config.json
bool save();            // écrit /config.json
void loadDefaults();
void toJson(JsonDocument &doc, bool withSecrets);
// Applique les champs présents dans `obj` ; renvoie true si un redémarrage est nécessaire.
bool fromJson(JsonVariantConst obj);
}  // namespace Config
