#include "web.h"

#include <AsyncJson.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

#include "clock.h"
#include "config.h"
#include "light.h"
#include "net.h"
#include "version.h"
#include "web_ui.h"

namespace Web {

static AsyncWebServer server(80);
static uint32_t rebootAt = 0;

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

static uint32_t parseColor(const char *s) {
  if (!s) return 0;
  if (*s == '#') s++;
  return strtoul(s, nullptr, 16) & 0xFFFFFF;
}

void begin() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send(200, "text/html; charset=utf-8", INDEX_HTML);
  });

  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/wifi/scan", HTTP_GET, handleScan);

  server.on("/api/config", HTTP_GET, [](AsyncWebServerRequest *req) {
    JsonDocument doc;
    Config::toJson(doc, false);
    sendJson(req, doc);
  });

  server.addHandler(new AsyncCallbackJsonWebHandler("/api/config", [](AsyncWebServerRequest *req, JsonVariant &json) {
    bool reboot = Config::fromJson(json);
    Config::save();
    Clock::applyTimezone();
    if (reboot) scheduleReboot();
    sendOk(req, reboot);
  }));

  server.addHandler(new AsyncCallbackJsonWebHandler("/api/wifi", [](AsyncWebServerRequest *req, JsonVariant &json) {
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
  }));

  server.addHandler(new AsyncCallbackJsonWebHandler("/api/light", [](AsyncWebServerRequest *req, JsonVariant &json) {
    bool on = json["on"] | Light::isOn();
    uint32_t color = json["color"].is<const char *>() ? parseColor(json["color"]) : Light::color();
    uint8_t level = json["level"] | Light::level();
    Light::setLamp(on, color, level);
    sendOk(req);
  }));

  // Réglage de l'heure depuis le navigateur (utile en point d'accès, sans Internet).
  server.addHandler(new AsyncCallbackJsonWebHandler("/api/time", [](AsyncWebServerRequest *req, JsonVariant &json) {
    uint32_t epoch = json["epoch"] | 0;
    if (epoch < 1700000000) {
      req->send(400, "application/json", "{\"error\":\"heure invalide\"}");
      return;
    }
    Clock::setUtc(epoch);
    sendOk(req);
  }));

  server.on("/api/reboot", HTTP_POST, [](AsyncWebServerRequest *req) {
    scheduleReboot();
    sendOk(req, true);
  });

  server.on("/api/wifi/forget", HTTP_POST, [](AsyncWebServerRequest *req) {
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
  if (rebootAt && (int32_t)(millis() - rebootAt) >= 0) {
    log_i("Redémarrage demandé");
    delay(100);
    ESP.restart();
  }
}

}  // namespace Web
