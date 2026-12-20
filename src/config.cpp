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
  AlarmSetting a;
  a.enabled = false;  // un exemple prêt à activer : 7 h en semaine, aurore de 30 min
  config.alarms = {a};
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
  doc["snoozeMin"] = config.snoozeMin;
  doc["sunsetMin"] = config.sunsetMin;
  doc["rampSec"] = config.rampSec;
  doc["alarmTimeoutMin"] = config.alarmTimeoutMin;
  JsonArray al = doc["alarms"].to<JsonArray>();
  for (const auto &a : config.alarms) {
    JsonObject o = al.add<JsonObject>();
    o["enabled"] = a.enabled;
    o["hour"] = a.hour;
    o["minute"] = a.minute;
    o["days"] = a.days;
    o["source"] = a.source;
    o["sunrise"] = a.sunrise;
    o["volume"] = a.volume;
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
  if (obj["snoozeMin"].is<int>()) config.snoozeMin = constrain(obj["snoozeMin"].as<int>(), 1, 60);
  if (obj["sunsetMin"].is<int>()) config.sunsetMin = constrain(obj["sunsetMin"].as<int>(), 1, 120);
  if (obj["rampSec"].is<int>()) config.rampSec = constrain(obj["rampSec"].as<int>(), 0, 255);
  if (obj["alarmTimeoutMin"].is<int>()) config.alarmTimeoutMin = constrain(obj["alarmTimeoutMin"].as<int>(), 1, 240);
  if (obj["alarms"].is<JsonArrayConst>()) {
    config.alarms.clear();
    for (JsonObjectConst o : obj["alarms"].as<JsonArrayConst>()) {
      if ((int)config.alarms.size() >= MAX_ALARMS) break;
      AlarmSetting a;
      a.enabled = o["enabled"] | true;
      a.hour = constrain(o["hour"] | 7, 0, 23);
      a.minute = constrain(o["minute"] | 0, 0, 59);
      a.days = (o["days"] | 0x1F) & 0x7F;
      a.source = o["source"] | "radio:0";
      a.sunrise = constrain(o["sunrise"] | 30, 0, 90);
      a.volume = constrain(o["volume"] | 35, 1, 100);
      config.alarms.push_back(a);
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
