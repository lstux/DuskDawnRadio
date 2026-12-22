#include "web.h"

#include <AsyncJson.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

#include "alarm.h"
#include "clock.h"
#include "config.h"
#include "light.h"
#include "logbuf.h"
#include "net.h"
#include "codec.h"
#include "ota.h"
#include "player.h"
#include "podcasts.h"
#include "version.h"
#include "web_ui.h"

namespace Web {

static AsyncWebServer server(80);
static uint32_t rebootAt = 0;
static volatile bool updaterPending = false;  // firmware reçu : bascule sur le programme de mise à jour

static void scheduleReboot(uint32_t delayMs = 1500) { rebootAt = millis() + delayMs; }

static void sendJson(AsyncWebServerRequest *req, JsonDocument &doc, int code = 200) {
  AsyncResponseStream *res = req->beginResponseStream("application/json");
  res->setCode(code);
  serializeJson(doc, *res);
  req->send(res);
}

static void sendOk(AsyncWebServerRequest *req, bool reboot = false) {
  JsonDocument doc;
  doc["ok"] = true;
  doc["reboot"] = reboot;
  sendJson(req, doc);
}

static void handleStatus(AsyncWebServerRequest *req) {
  JsonDocument doc;
  doc["time"] = Clock::nowString();
  doc["epoch"] = (uint32_t)time(nullptr);
  doc["timeValid"] = Clock::timeValid();
  doc["ntpSynced"] = Clock::ntpSynced();
  doc["rtc"] = Clock::rtcPresent();
  float t = Clock::rtcTemperature();
  if (!isnan(t)) doc["temperature"] = t;

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  const char *modes[] = {"connecting", "station", "ap"};
  wifi["mode"] = modes[(int)Net::mode()];
  wifi["ssid"] = config.wifiSsid;
  wifi["ip"] = Net::ip();
  if (WiFi.status() == WL_CONNECTED) wifi["rssi"] = WiFi.RSSI();
  if (Net::apActive()) wifi["ap"] = Net::apSsid();

  JsonObject light = doc["light"].to<JsonObject>();
  light["on"] = Light::isOn();
  char hex[8];
  snprintf(hex, sizeof(hex), "#%06lX", (unsigned long)Light::color());
  light["color"] = hex;
  light["level"] = Light::level();

  Player::Status ps = Player::status();
  JsonObject pl = doc["player"].to<JsonObject>();
  pl["source"] = Player::sourceName(ps.source);
  pl["active"] = ps.active;
  pl["running"] = ps.running;
  pl["paused"] = ps.paused;
  pl["station"] = ps.station;
  pl["profile"] = ps.profile;
  pl["title"] = ps.title;
  pl["streamTitle"] = ps.streamTitle;
  pl["error"] = ps.error;
  pl["bitrate"] = ps.bitrate;
  pl["codec"] = ps.codec;
  pl["position"] = ps.position;
  pl["duration"] = ps.duration;
  pl["volume"] = ps.volume;

  Alarm::statusJson(doc["alarm"].to<JsonObject>());

  JsonObject sys = doc["system"].to<JsonObject>();
  sys["uptime"] = millis() / 1000;
  sys["heap"] = ESP.getFreeHeap();
  sys["psram"] = ESP.getFreePsram();
  sys["version"] = FIRMWARE_VERSION;
  sendJson(req, doc);
}

static void handleScan(AsyncWebServerRequest *req) {
  JsonDocument doc;
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_FAILED) {
    WiFi.scanNetworks(true);  // asynchrone : le client redemande
    doc["scanning"] = true;
  } else if (n == WIFI_SCAN_RUNNING) {
    doc["scanning"] = true;
  } else {
    JsonArray arr = doc["networks"].to<JsonArray>();
    for (int i = 0; i < n; i++) {
      JsonObject o = arr.add<JsonObject>();
      o["ssid"] = WiFi.SSID(i);
      o["rssi"] = WiFi.RSSI(i);
      o["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    }
    WiFi.scanDelete();
  }
  sendJson(req, doc);
}

// Requête POST en JSON sur une URL exacte (sans exact, "/api/wifi" capterait aussi "/api/wifi/forget").
static void postJson(const char *uri, ArJsonRequestHandlerFunction fn) {
  auto *h = new AsyncCallbackJsonWebHandler(AsyncURIMatcher::exact(uri), fn);
  h->setMethod(HTTP_POST);
  server.addHandler(h);
}

static uint32_t parseColor(const char *s) {
  if (!s) return 0;
  if (*s == '#') s++;
  return strtoul(s, nullptr, 16) & 0xFFFFFF;
}

void begin() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on(AsyncURIMatcher::exact("/api/status"), HTTP_GET, handleStatus);

  // Journal : /api/log?since=N renvoie le texte écrit depuis la position N.
  server.on(AsyncURIMatcher::exact("/api/log"), HTTP_GET, [](AsyncWebServerRequest *req) {
    uint32_t since = req->hasParam("since") ? strtoul(req->getParam("since")->value().c_str(), nullptr, 10) : 0;
    String text;
    bool truncated;
    uint32_t pos = LogBuf::read(since, text, truncated);
    JsonDocument doc;
    doc["pos"] = pos;
    doc["truncated"] = truncated;
    doc["text"] = text;
    sendJson(req, doc);
  });

  // État détaillé de la carte, pour le diagnostic.
  server.on(AsyncURIMatcher::exact("/api/sysinfo"), HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    doc["version"] = FIRMWARE_VERSION;
    doc["build"] = __DATE__ " " __TIME__;
    doc["resetReason"] = LogBuf::resetReason();
    doc["uptime"] = millis() / 1000;
    doc["chip"] = String(ESP.getChipModel()) + " rev " + ESP.getChipRevision() + ", " + ESP.getCpuFreqMHz() + " MHz";
    doc["audioCodec"] = Codec::name();
    doc["sdk"] = ESP.getSdkVersion();
    doc["flashSize"] = ESP.getFlashChipSize();
    doc["sketchSize"] = ESP.getSketchSize();
    doc["sketchSpace"] = ESP.getFreeSketchSpace() + ESP.getSketchSize();
    const esp_partition_t *run = esp_ota_get_running_partition();
    if (run) doc["partition"] = run->label;
    doc["heapFree"] = ESP.getFreeHeap();
    doc["heapMin"] = ESP.getMinFreeHeap();
    doc["heapMaxBlock"] = ESP.getMaxAllocHeap();
    doc["psramSize"] = ESP.getPsramSize();
    doc["psramFree"] = ESP.getFreePsram();
    doc["psramMin"] = ESP.getMinFreePsram();
    doc["fsUsed"] = LittleFS.usedBytes();
    doc["fsTotal"] = LittleFS.totalBytes();
    JsonObject w = doc["wifi"].to<JsonObject>();
    w["status"] = (int)WiFi.status();
    w["mode"] = (int)WiFi.getMode();
    w["ssid"] = WiFi.SSID();
    w["bssid"] = WiFi.BSSIDstr();
    w["channel"] = WiFi.channel();
    w["rssi"] = WiFi.RSSI();
    w["ip"] = WiFi.localIP().toString();
    w["gateway"] = WiFi.gatewayIP().toString();
    w["dns0"] = WiFi.STA.dnsIP(0).toString();
    w["dns1"] = WiFi.STA.dnsIP(1).toString();
    w["mac"] = WiFi.macAddress();
    w["hostname"] = WiFi.getHostname();
    sendJson(req, doc);
  });
  server.on(AsyncURIMatcher::exact("/api/wifi/scan"), HTTP_GET, handleScan);

  server.on(AsyncURIMatcher::exact("/api/config"), HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    Config::toJson(doc, false);
    sendJson(req, doc);
  });

  postJson("/api/config", [](AsyncWebServerRequest *req, JsonVariant &json) {
    bool reboot = Config::fromJson(json);
    Config::save();
    Clock::applyTimezone();
    if (reboot) scheduleReboot();
    sendOk(req, reboot);
  });

  postJson("/api/wifi", [](AsyncWebServerRequest *req, JsonVariant &json) {
    String ssid = json["ssid"] | "";
    if (!ssid.length()) {
      req->send(400, "application/json", "{\"error\":\"ssid manquant\"}");
      return;
    }
    config.wifiSsid = ssid;
    config.wifiPass = json["pass"] | "";
    Config::save();
    scheduleReboot();
    sendOk(req, true);
  });

  postJson("/api/light", [](AsyncWebServerRequest *req, JsonVariant &json) {
    bool on = json["on"] | Light::isOn();
    uint32_t color = json["color"].is<const char *>() ? parseColor(json["color"]) : Light::color();
    uint8_t level = json["level"] | Light::level();
    Light::setLamp(on, color, level);
    sendOk(req);
  });

  // Lecteur : {"action": "station", "index": 2} | "stop" | "pause" | "next" | "prev"
  //           | "volume" (value 0-100) | "seek" (value en secondes, +/-) | "url" (url, title)
  postJson("/api/player", [](AsyncWebServerRequest *req, JsonVariant &json) {
    String action = json["action"] | "";
    if (action == "station") Player::playStation(json["profile"] | -1, json["index"] | 0);
    else if (action == "stop") Player::stop();
    else if (action == "pause") Player::togglePause();
    else if (action == "toggle") Player::togglePlay();
    else if (action == "next") Player::nextStation();
    else if (action == "prev") Player::prevStation();
    else if (action == "volume") Player::setVolume(json["value"] | 30);
    else if (action == "seek") Player::seek(json["value"] | 0);
    else if (action == "url" && json["url"].is<const char *>())
      Player::playUrl(json["url"].as<String>(), json["title"] | "", Player::Source::Radio);
    else {
      req->send(400, "application/json", "{\"error\":\"action inconnue\"}");
      return;
    }
    req->send(200, "application/json", "{\"ok\":true}");
  });

  // Épisodes d'un podcast : /api/podcast?p=0&i=0[&refresh=1] ; répondre "loading" puis redemander.
  server.on(AsyncURIMatcher::exact("/api/podcast"), HTTP_GET, [](AsyncWebServerRequest *req) {
    int p = req->hasParam("p") ? req->getParam("p")->value().toInt() : -1;
    int i = req->hasParam("i") ? req->getParam("i")->value().toInt() : -1;
    String url = Podcasts::urlOf(p, i);
    Podcasts::request(url, req->hasParam("refresh"));
    JsonDocument doc;
    Podcasts::toJson(url, doc);
    sendJson(req, doc);
  });

  postJson("/api/podcast/play", [](AsyncWebServerRequest *req, JsonVariant &json) {
    Podcasts::Episode ep;
    if (!Podcasts::episode(Podcasts::urlOf(json["p"] | -1, json["i"] | -1), json["ep"] | -1, ep)) {
      req->send(404, "application/json", "{\"error\":\"épisode introuvable, recharge la liste\"}");
      return;
    }
    Player::playUrl(ep.url, ep.title, Player::Source::Podcast);
    req->send(200, "application/json", "{\"ok\":true}");
  });

  // Réveil : {"action": "stop" | "snooze" | "test" (sec, index) | "sunset" (minutes) | "cancelSunset"}
  postJson("/api/alarm", [](AsyncWebServerRequest *req, JsonVariant &json) {
    String action = json["action"] | "";
    if (action == "stop") Alarm::stop();
    else if (action == "snooze") Alarm::snooze();
    else if (action == "test") Alarm::test(constrain(json["sec"] | 60, 0, 3600), json["profile"] | -1, json["index"] | 0);
    else if (action == "sunset") Alarm::startSunset(constrain(json["minutes"] | 0, 0, 120));
    else if (action == "cancelSunset") Alarm::cancelSunset();
    else {
      req->send(400, "application/json", "{\"error\":\"action inconnue\"}");
      return;
    }
    req->send(200, "application/json", "{\"ok\":true}");
  });

  // Mise à jour : {"action": "check" | "install"} ; état dans GET /api/update.
  server.on(AsyncURIMatcher::exact("/api/update"), HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    Ota::statusJson(doc.to<JsonObject>());
    sendJson(req, doc);
  });
  postJson("/api/update", [](AsyncWebServerRequest *req, JsonVariant &json) {
    String action = json["action"] | "";
    if (action == "check") Ota::check();
    else if (action == "install") Ota::install();
    req->send(200, "application/json", "{\"ok\":true}");
  });
  // Envoi manuel d'un firmware.bin (formulaire multipart).
  static String uploadError;
  server.on(
      AsyncURIMatcher::exact("/api/update/upload"), HTTP_POST,
      [](AsyncWebServerRequest *req) {
        if (uploadError.length()) {
          JsonDocument doc;
          doc["error"] = uploadError;
          sendJson(req, doc, 400);
          return;
        }
        req->send(200, "application/json", "{\"ok\":true,\"reboot\":true}");
        updaterPending = true;
      },
      [](AsyncWebServerRequest *req, const String &, size_t index, uint8_t *data, size_t len, bool final) {
        if (index == 0) uploadError = "";
        if (uploadError.length()) return;  // on ignore la suite après une erreur
        String err;
        if (!Ota::uploadChunk(index, data, len, final, err)) uploadError = err;
      });

  // Réglage de l'heure depuis le navigateur (utile en point d'accès, sans Internet).
  postJson("/api/time", [](AsyncWebServerRequest *req, JsonVariant &json) {
    uint32_t epoch = json["epoch"] | 0;
    if (epoch < 1700000000) {
      req->send(400, "application/json", "{\"error\":\"heure invalide\"}");
      return;
    }
    Clock::setUtc(epoch);
    sendOk(req);
  });

  server.on(AsyncURIMatcher::exact("/api/reboot"), HTTP_POST, [](AsyncWebServerRequest *req) {
    scheduleReboot();
    sendOk(req, true);
  });

  server.on(AsyncURIMatcher::exact("/api/wifi/forget"), HTTP_POST, [](AsyncWebServerRequest *req) {
    config.wifiSsid = "";
    config.wifiPass = "";
    Config::save();
    scheduleReboot();
    sendOk(req, true);
  });

  // Portail captif : en point d'accès, toute URL inconnue renvoie vers l'interface.
  server.onNotFound([](AsyncWebServerRequest *req) {
    if (Net::apActive() && !req->url().startsWith("/api/")) {
      req->redirect("http://" + WiFi.softAPIP().toString() + "/");
    } else {
      req->send(404, "text/plain", "Introuvable");
    }
  });

  server.begin();
  log_i("Interface web démarrée");
}

void loop() {
  if (updaterPending) {
    updaterPending = false;
    delay(500);  // laisse partir la réponse
    Ota::rebootToUpdater();
  }
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) {
    log_i("Redémarrage demandé");
    delay(100);
    ESP.restart();
  }
}

}  // namespace Web
