#include "config.h"

#include <LittleFS.h>

AppConfig config;
std::recursive_mutex configMutex;

static const char *CONFIG_PATH = "/config.json";

void defaultProfiles(std::vector<Profile> &out);  // defaults.cpp
extern const uint8_t COLLECTION_VERSION;
bool applyCollectionUpdates(std::vector<Profile> &profiles, uint8_t from);

namespace Config {

Profile &profile(int i) {
  if (config.profiles.empty()) config.profiles.push_back(Profile{"Famille"});
  if (i < 0 || i >= (int)config.profiles.size()) i = activeIndex();
  return config.profiles[i];
}

int activeIndex() {
  if (config.profiles.empty()) return 0;
  return config.activeProfile < config.profiles.size() ? config.activeProfile : 0;
}

void loadDefaults() {
  config = AppConfig();
  defaultProfiles(config.profiles);
  config.collection = COLLECTION_VERSION;
}

// --- Sérialisation d'un profil ---
static void profileToJson(const Profile &p, JsonObject o) {
  o["name"] = p.name;
  o["lastStation"] = p.lastStation;
  JsonArray st = o["stations"].to<JsonArray>();
  for (const auto &s : p.stations) {
    JsonObject e = st.add<JsonObject>();
    e["name"] = s.name;
    e["url"] = s.url;
    if (s.icon.length()) e["icon"] = s.icon;
  }
  JsonArray pc = o["podcasts"].to<JsonArray>();
  for (const auto &s : p.podcasts) {
    JsonObject e = pc.add<JsonObject>();
    e["name"] = s.name;
    e["url"] = s.url;
    if (s.icon.length()) e["icon"] = s.icon;
  }
  JsonArray al = o["alarms"].to<JsonArray>();
  for (const auto &a : p.alarms) {
    JsonObject e = al.add<JsonObject>();
    e["enabled"] = a.enabled;
    e["hour"] = a.hour;
    e["minute"] = a.minute;
    e["days"] = a.days;
    e["source"] = a.source;
    e["sunrise"] = a.sunrise;
    e["volume"] = a.volume;
  }
}

// Applique à `p` les champs présents dans `o` (listes remplacées en entier).
static void profileFromJson(Profile &p, JsonVariantConst o) {
  if (o["name"].is<const char *>() && strlen(o["name"]) > 0) p.name = o["name"].as<String>();
  if (o["lastStation"].is<int>()) p.lastStation = max(0, o["lastStation"].as<int>());
  if (o["stations"].is<JsonArrayConst>()) {
    p.stations.clear();
    for (JsonObjectConst s : o["stations"].as<JsonArrayConst>()) {
      String name = s["name"] | "";
      String url = s["url"] | "";
      String icon = s["icon"] | "";
      if (url.length()) p.stations.push_back({name.length() ? name : url, url, icon});
    }
  }
  if (o["podcasts"].is<JsonArrayConst>()) {
    p.podcasts.clear();
    for (JsonObjectConst s : o["podcasts"].as<JsonArrayConst>()) {
      String name = s["name"] | "";
      String url = s["url"] | "";
      String icon = s["icon"] | "";
      if (url.length()) p.podcasts.push_back({name.length() ? name : url, url, icon});
    }
  }
  if (o["alarms"].is<JsonArrayConst>()) {
    p.alarms.clear();
    for (JsonObjectConst e : o["alarms"].as<JsonArrayConst>()) {
      if ((int)p.alarms.size() >= MAX_ALARMS) break;
      AlarmSetting a;
      a.enabled = e["enabled"] | true;
      a.hour = constrain(e["hour"] | 7, 0, 23);
      a.minute = constrain(e["minute"] | 0, 0, 59);
      a.days = (e["days"] | 0x1F) & 0x7F;
      a.source = e["source"] | "radio:0";
      a.sunrise = constrain(e["sunrise"] | 30, 0, 90);
      a.volume = constrain(e["volume"] | 35, 1, 100);
      p.alarms.push_back(a);
    }
  }
}

void toJson(JsonDocument &doc, bool withSecrets) {
  std::lock_guard<std::recursive_mutex> lock(configMutex);
  doc["hostname"] = config.hostname;
  doc["wifiSsid"] = config.wifiSsid;
  doc["tz"] = config.tz;
  doc["ntpServer"] = config.ntpServer;
  doc["ledCount"] = config.ledCount;
  doc["ledBrightness"] = config.ledBrightness;
  doc["volume"] = config.volume;
  if (withSecrets) {
    doc["wifiPass"] = config.wifiPass;
    doc["apPass"] = config.apPass;
  } else {
    doc["wifiPassSet"] = config.wifiPass.length() > 0;
  }
  doc["snoozeMin"] = config.snoozeMin;
  doc["sunsetMin"] = config.sunsetMin;
  doc["rampSec"] = config.rampSec;
  doc["alarmTimeoutMin"] = config.alarmTimeoutMin;
  doc["activeProfile"] = activeIndex();
  doc["collection"] = config.collection;
  JsonArray pr = doc["profiles"].to<JsonArray>();
  for (const auto &p : config.profiles) profileToJson(p, pr.add<JsonObject>());
}

bool fromJson(JsonVariantConst obj) {
  std::lock_guard<std::recursive_mutex> lock(configMutex);
  bool reboot = false;
  auto setStr = [&](const char *key, String &field, bool needsReboot) {
    if (obj[key].is<const char *>()) {
      String v = obj[key].as<String>();
      if (v != field) {
        field = v;
        reboot |= needsReboot;
      }
    }
  };
  setStr("hostname", config.hostname, true);
  setStr("wifiSsid", config.wifiSsid, true);
  setStr("wifiPass", config.wifiPass, true);
  setStr("apPass", config.apPass, true);
  setStr("tz", config.tz, false);
  setStr("ntpServer", config.ntpServer, false);

  if (obj["ledCount"].is<int>()) {
    uint16_t n = constrain(obj["ledCount"].as<int>(), 1, 300);
    if (n != config.ledCount) {
      config.ledCount = n;
      reboot = true;  // FastLED fixe la taille du bandeau au démarrage
    }
  }
  if (obj["ledBrightness"].is<int>()) config.ledBrightness = constrain(obj["ledBrightness"].as<int>(), 1, 255);
  if (obj["volume"].is<int>()) config.volume = constrain(obj["volume"].as<int>(), 0, 100);
  if (obj["snoozeMin"].is<int>()) config.snoozeMin = constrain(obj["snoozeMin"].as<int>(), 1, 60);
  if (obj["sunsetMin"].is<int>()) config.sunsetMin = constrain(obj["sunsetMin"].as<int>(), 1, 120);
  if (obj["rampSec"].is<int>()) config.rampSec = constrain(obj["rampSec"].as<int>(), 0, 255);
  if (obj["alarmTimeoutMin"].is<int>()) config.alarmTimeoutMin = constrain(obj["alarmTimeoutMin"].as<int>(), 1, 240);

  // Tous les profils d'un coup (fichier de configuration, sauvegarde restaurée).
  if (obj["profiles"].is<JsonArrayConst>()) {
    config.profiles.clear();
    for (JsonVariantConst o : obj["profiles"].as<JsonArrayConst>()) {
      if ((int)config.profiles.size() >= MAX_PROFILES) break;
      Profile p;
      profileFromJson(p, o);
      if (p.name.isEmpty()) p.name = "Profil " + String(config.profiles.size() + 1);
      config.profiles.push_back(p);
    }
  }

  // Gestion des profils depuis l'interface.
  if (obj["addProfile"].is<const char *>() && (int)config.profiles.size() < MAX_PROFILES) {
    Profile p;
    p.name = obj["addProfile"].as<String>();
    if (p.name.isEmpty()) p.name = "Profil " + String(config.profiles.size() + 1);
    // Point de départ : les stations du profil actif.
    if (!config.profiles.empty()) p.stations = profile().stations;
    config.profiles.push_back(p);
    config.activeProfile = config.profiles.size() - 1;
  }
  if (obj["deleteProfile"].is<int>() && config.profiles.size() > 1) {
    int i = obj["deleteProfile"].as<int>();
    if (i >= 0 && i < (int)config.profiles.size()) {
      config.profiles.erase(config.profiles.begin() + i);
      if (config.activeProfile >= config.profiles.size() || config.activeProfile == i) config.activeProfile = 0;
      else if (config.activeProfile > i) config.activeProfile--;
    }
  }
  if (obj["collection"].is<int>()) config.collection = obj["collection"].as<int>();
  if (obj["activeProfile"].is<int>()) {
    int i = obj["activeProfile"].as<int>();
    if (i >= 0 && i < (int)config.profiles.size()) config.activeProfile = i;
  }

  // Modification d'un profil : {"profile": 1, "stations": [...]} ; sans "profile", le profil actif.
  if (obj["stations"].is<JsonArrayConst>() || obj["podcasts"].is<JsonArrayConst>() ||
      obj["alarms"].is<JsonArrayConst>() || obj["name"].is<const char *>() || obj["lastStation"].is<int>()) {
    profileFromJson(profile(obj["profile"] | -1), obj);
  }
  return reboot;
}

bool save() {
  std::lock_guard<std::recursive_mutex> lock(configMutex);
  JsonDocument doc;
  toJson(doc, true);
  File f = LittleFS.open(CONFIG_PATH, "w");
  if (!f) {
    log_e("Impossible d'écrire %s", CONFIG_PATH);
    return false;
  }
  serializeJsonPretty(doc, f);
  f.close();
  return true;
}

void begin() {
  if (!LittleFS.begin(true)) {  // formate au premier démarrage
    log_e("LittleFS indisponible, configuration par défaut");
    loadDefaults();
    return;
  }
  loadDefaults();
  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f) {
    log_i("Pas de configuration, création des valeurs par défaut");
    save();
    return;
  }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    log_e("config.json illisible (%s), valeurs par défaut", err.c_str());
    return;
  }
  if (!doc["profiles"].is<JsonArray>()) {
    // Ancien format (v0.3 et avant, une seule liste) : on garde réglages et WiFi,
    // et on part de la collection familiale par défaut.
    doc.remove("stations");
    doc.remove("podcasts");
    doc.remove("alarms");
    doc.remove("lastStation");
    fromJson(doc.as<JsonVariantConst>());
    save();
    log_i("Configuration convertie au format avec profils");
    return;
  }
  config.collection = 1;  // fichiers écrits avant le suivi des versions de la collection
  fromJson(doc.as<JsonVariantConst>());
  if (config.collection < COLLECTION_VERSION) {
    applyCollectionUpdates(config.profiles, config.collection);
    config.collection = COLLECTION_VERSION;
    save();
  }
}

}  // namespace Config
