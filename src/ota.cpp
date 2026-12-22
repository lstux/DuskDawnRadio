#include "ota.h"

#include <HTTPClient.h>
#include <MD5Builder.h>
#include <NetworkClientSecure.h>
#include <SD_MMC.h>
#include <WiFi.h>
#include <esp_ota_ops.h>

#include <mutex>

#include "player.h"
#include "version.h"

#ifndef FW_BUILD
#define FW_BUILD "dev"
#endif

namespace Ota {

static const char *MANIFEST_URL = "https://lstux.github.io/DuskDawnRadio/firmware/manifest.json";
static const char *UPDATE_BIN = "/update.bin";
static const char *UPDATE_MD5 = "/update.md5";

enum class State : uint8_t { Idle, Checking, UpToDate, Available, Downloading, Ready, Error };
static const char *STATE_NAMES[] = {"idle", "checking", "uptodate", "available", "downloading", "ready", "error"};

static std::mutex mtx;
static State state = State::Idle;
static String remoteVersion, remotePath, remoteMd5, error;
static uint32_t remoteSize = 0, progress = 0;
static TaskHandle_t task = nullptr;
static bool sdMounted = false;

// Envoi manuel
static File upFile;
static MD5Builder upMd5;

String localVersion() { return String(FIRMWARE_VERSION) + "+" + FW_BUILD; }

static const esp_partition_t *updaterPartition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
}

bool supported() { return updaterPartition() != nullptr; }

static void setState(State s, const String &err = "") {
  std::lock_guard<std::mutex> l(mtx);
  state = s;
  error = err;
}

static bool mountSd(String &err) {
  if (sdMounted) return true;
  sdMounted = SD_MMC.begin("/sdcard", true);  // mode 1 bit (DIP 1 et 3 sur ON)
  if (!sdMounted) err = "Carte SD absente ou illisible (DIP 1 et 3 sur ON ?)";
  return sdMounted;
}

void rebootToUpdater() {
  const esp_partition_t *p = updaterPartition();
  if (!p) return;
  Player::stop();
  log_i("Redémarrage sur le programme de mise à jour");
  delay(500);
  esp_ota_set_boot_partition(p);
  ESP.restart();
}

static bool fetchManifest(String &err) {
  NetworkClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(10000);
  if (!http.begin(client, MANIFEST_URL)) {
    err = "URL invalide";
    return false;
  }
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    err = code < 0 ? HTTPClient::errorToString(code) : "HTTP " + String(code);
    http.end();
    return false;
  }
  JsonDocument doc;
  DeserializationError e = deserializeJson(doc, http.getString());
  http.end();
  if (e || !doc["ota"]["path"].is<const char *>()) {
    err = "Manifeste illisible";
    return false;
  }
  std::lock_guard<std::mutex> l(mtx);
  remoteVersion = doc["version"] | "";
  remotePath = doc["ota"]["path"] | "";
  remoteMd5 = doc["ota"]["md5"] | "";
  remoteSize = doc["ota"]["size"] | 0;
  return true;
}

static void checkTask(void *) {
  String err;
  if (fetchManifest(err)) {
    setState(remoteVersion == localVersion() ? State::UpToDate : State::Available);
  } else {
    setState(State::Error, err);
  }
  task = nullptr;
  vTaskDelete(nullptr);
}

void check() {
  if (task || state == State::Downloading) return;
  if (WiFi.status() != WL_CONNECTED) {
    setState(State::Error, "Pas de connexion WiFi");
    return;
  }
  setState(State::Checking);
  xTaskCreatePinnedToCore(checkTask, "otacheck", 8192, nullptr, 1, &task, 0);
}

static void downloadTask(void *) {
  String err;
  String url, md5;
  uint32_t size;
  {
    std::lock_guard<std::mutex> l(mtx);
    String base = MANIFEST_URL;
    url = base.substring(0, base.lastIndexOf('/') + 1) + remotePath;
    md5 = remoteMd5;
    size = remoteSize;
  }
  do {
    if (!mountSd(err)) break;
    if (size && SD_MMC.totalBytes() - SD_MMC.usedBytes() < size + 65536) {
      err = "Plus assez de place sur la carte SD";
      break;
    }
    NetworkClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setTimeout(15000);
    if (!http.begin(client, url)) {
      err = "URL invalide";
      break;
    }
    int code = http.GET();
    if (code != HTTP_CODE_OK) {
      err = code < 0 ? HTTPClient::errorToString(code) : "HTTP " + String(code);
      http.end();
      break;
    }
    int len = http.getSize();
    File f = SD_MMC.open(UPDATE_BIN, FILE_WRITE);
    if (!f) {
      err = "Écriture impossible sur la carte SD";
      http.end();
      break;
    }
    MD5Builder h;
    h.begin();
    NetworkClient *s = http.getStreamPtr();
    static uint8_t buf[4096];
    uint32_t done = 0, last = millis();
    while (http.connected() && (len < 0 || done < (uint32_t)len)) {
      size_t avail = s->available();
      if (!avail) {
        if (millis() - last > 15000) break;
        delay(2);
        continue;
      }
      int n = s->readBytes(buf, min(avail, sizeof(buf)));
      if (n <= 0) continue;
      if (f.write(buf, n) != (size_t)n) {
        err = "Carte SD pleine ou en erreur";
        break;
      }
      h.add(buf, n);
      done += n;
      last = millis();
      std::lock_guard<std::mutex> l(mtx);
      progress = len > 0 ? done * 100 / len : 0;
    }
    f.close();
    http.end();
    if (err.length()) break;
    if (len > 0 && done != (uint32_t)len) {
      err = "Téléchargement interrompu";
      break;
    }
    h.calculate();
    if (md5.length() && !md5.equalsIgnoreCase(h.toString())) {
      err = "Fichier corrompu (md5)";
      break;
    }
    File m = SD_MMC.open(UPDATE_MD5, FILE_WRITE);
    m.print(h.toString());
    m.close();
  } while (false);

  if (err.length()) {
    SD_MMC.remove(UPDATE_BIN);
    setState(State::Error, err);
    log_e("Mise à jour : %s", err.c_str());
    task = nullptr;
    vTaskDelete(nullptr);
    return;
  }
  setState(State::Ready);
  log_i("Mise à jour téléchargée, installation");
  delay(1500);  // laisse l'interface afficher « installation »
  rebootToUpdater();
  vTaskDelete(nullptr);
}

bool install() {
  if (!supported()) {
    setState(State::Error, "Un flash USB est nécessaire une fois (nouvelle organisation de la mémoire)");
    return false;
  }
  if (task || remotePath.isEmpty()) return false;
  Player::stop();
  {
    std::lock_guard<std::mutex> l(mtx);
    state = State::Downloading;
    progress = 0;
    error = "";
  }
  return xTaskCreatePinnedToCore(downloadTask, "otadl", 10240, nullptr, 1, &task, 0) == pdPASS;
}

bool uploadChunk(size_t index, const uint8_t *data, size_t len, bool final, String &err) {
  if (index == 0) {
    if (!supported()) {
      err = "Un flash USB est nécessaire une fois (nouvelle organisation de la mémoire)";
      return false;
    }
    if (!mountSd(err)) return false;
    if (len == 0 || data[0] != 0xE9) {
      err = "Ce n'est pas un firmware ESP32 (firmware.bin attendu)";
      return false;
    }
    Player::stop();
    upFile = SD_MMC.open(UPDATE_BIN, FILE_WRITE);
    if (!upFile) {
      err = "Écriture impossible sur la carte SD";
      return false;
    }
    upMd5.begin();
    setState(State::Downloading);
  }
  if (!upFile) {
    err = "Envoi interrompu";
    return false;
  }
  if (len && upFile.write(data, len) != len) {
    upFile.close();
    SD_MMC.remove(UPDATE_BIN);
    err = "Carte SD pleine ou en erreur";
    setState(State::Error, err);
    return false;
  }
  upMd5.add(data, len);
  {
    std::lock_guard<std::mutex> l(mtx);
    progress = 0;
  }
  if (final) {
    upFile.close();
    upMd5.calculate();
    File m = SD_MMC.open(UPDATE_MD5, FILE_WRITE);
    m.print(upMd5.toString());
    m.close();
    setState(State::Ready);
    log_i("Firmware reçu (%u octets), installation", (unsigned)(index + len));
  }
  return true;
}

void statusJson(JsonObject o) {
  std::lock_guard<std::mutex> l(mtx);
  o["supported"] = supported();
  o["local"] = localVersion();
  o["state"] = STATE_NAMES[(int)state];
  if (remoteVersion.length()) o["remote"] = remoteVersion;
  if (state == State::Downloading) o["progress"] = progress;
  if (error.length()) o["error"] = error;
}

}  // namespace Ota
