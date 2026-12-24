#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <mutex>
#include <vector>

struct Station {
  String name;
  String url;
  String icon;  // adresse d'une image (téléchargée par le navigateur, pas par la carte)
};

struct Podcast {
  String name;
  String url;  // flux RSS
  String icon;  // pochette, remplie automatiquement depuis le flux si vide
};

// Un réveil. days : bit 0 = lundi ... bit 6 = dimanche ; 0 = une seule fois (se désactive après).
struct AlarmSetting {
  bool enabled = true;
  uint8_t hour = 7;
  uint8_t minute = 0;
  uint8_t days = 0x1F;         // lundi à vendredi
  String source = "radio:0";   // "radio:N", "podcast:N" (dernier épisode) ou "bip"
  uint8_t sunrise = 30;        // durée de l'aurore avant l'heure du réveil, en minutes (0 = sans)
  uint8_t volume = 35;         // volume atteint en fin de montée (0-100)
};

static const int MAX_ALARMS = 8;
static const int MAX_PROFILES = 6;

// Un profil par personne : ses radios, ses podcasts, ses réveils.
struct Profile {
  String name;
  int16_t lastStation = 0;  // reprise par la touche lecture
  std::vector<Station> stations;
  std::vector<Podcast> podcasts;
  std::vector<AlarmSetting> alarms;  // source "radio:N" / "podcast:N" = listes de ce profil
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

  // Profils (tous les réveils de tous les profils sont actifs ; le profil actif sert aux touches)
  std::vector<Profile> profiles;
  uint8_t activeProfile = 0;
  uint8_t collection = 0;  // version de la collection par défaut déjà proposée (voir defaults.cpp)

  // Réveil et crépuscule
  uint8_t snoozeMin = 9;
  uint8_t sunsetMin = 30;      // durée par défaut du crépuscule (extinction progressive)
  uint8_t rampSec = 60;        // montée du volume au réveil
  uint8_t alarmTimeoutMin = 60;  // arrêt automatique d'un réveil que personne n'arrête
};

extern AppConfig config;
// Protège `config` : l'interface web, le lecteur audio et la boucle principale tournent dans des tâches différentes.
extern std::recursive_mutex configMutex;

namespace Config {
// Profil n° i (ou le profil actif si i est hors limites). À appeler sous configMutex.
Profile &profile(int i = -1);
int activeIndex();
void begin();           // monte LittleFS et charge /config.json
bool save();            // écrit /config.json
void loadDefaults();
void toJson(JsonDocument &doc, bool withSecrets);
// Applique les champs présents dans `obj` ; renvoie true si un redémarrage est nécessaire.
bool fromJson(JsonVariantConst obj);
}  // namespace Config
