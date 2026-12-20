#include "config.h"

#include <LittleFS.h>

AppConfig config;
std::recursive_mutex configMutex;

static const char *CONFIG_PATH = "/config.json";

namespace Config {

void loadDefaults() {
  config = AppConfig();
  config.stations = {
      {"France Inter", "http://icecast.radiofrance.fr/franceinter-midfi.mp3"},
      {"FIP", "http://icecast.radiofrance.fr/fip-midfi.mp3"},
      {"France Culture", "http://icecast.radiofrance.fr/franceculture-midfi.mp3"},
      {"franceinfo", "http://icecast.radiofrance.fr/franceinfo-midfi.mp3"},
      {"France Musique", "http://icecast.radiofrance.fr/francemusique-midfi.mp3"},
  };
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
  doc["lastStation"] = config.lastStation;
  if (withSecrets) {
    doc["wifiPass"] = config.wifiPass;
    doc["apPass"] = config.apPass;
  } else {
    doc["wifiPassSet"] = config.wifiPass.length() > 0;
  }
  JsonArray st = doc["stations"].to<JsonArray>();
  for (const auto &s : config.stations) {
    JsonObject o = st.add<JsonObject>();
    o["name"] = s.name;
    o["url"] = s.url;
  }
  JsonArray pc = doc["podcasts"].to<JsonArray>();
  for (const auto &p : config.podcasts) {
    JsonObject o = pc.add<JsonObject>();
    o["name"] = p.name;
    o["url"] = p.url;
  }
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
  if (obj["lastStation"].is<int>()) config.lastStation = max(0, obj["lastStation"].as<int>());

  if (obj["stations"].is<JsonArrayConst>()) {
    config.stations.clear();
    for (JsonObjectConst s : obj["stations"].as<JsonArrayConst>()) {
      String name = s["name"] | "";
      String url = s["url"] | "";
      if (url.length()) config.stations.push_back({name.length() ? name : url, url});
    }
  }
  if (obj["podcasts"].is<JsonArrayConst>()) {
    config.podcasts.clear();
    for (JsonObjectConst p : obj["podcasts"].as<JsonArrayConst>()) {
      String name = p["name"] | "";
      String url = p["url"] | "";
      if (url.length()) config.podcasts.push_back({name.length() ? name : url, url});
    }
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
  fromJson(doc.as<JsonVariantConst>());
}

}  // namespace Config
