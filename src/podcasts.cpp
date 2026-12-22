#include "podcasts.h"

#ifndef PODCASTS_NO_NETWORK
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include <esp_heap_caps.h>
#include <WiFi.h>

#include <mutex>

#include "config.h"
#endif

namespace Podcasts {

// ---------------------------------------------------------------------------
// Analyse RSS minimale : <item>, <title>, <enclosure url="">, <pubDate>, <itunes:duration>.
// ---------------------------------------------------------------------------

static const size_t MAX_TAG = 1024;
static const size_t MAX_TEXT = 400;
static const uint32_t END_CDATA = (']' << 16) | (']' << 8) | '>';
static const uint32_t END_COMMENT = ('-' << 16) | ('-' << 8) | '>';

static void appendUtf8(String &out, uint32_t cp) {
  if (cp < 0x80) {
    out += (char)cp;
  } else if (cp < 0x800) {
    out += (char)(0xC0 | (cp >> 6));
    out += (char)(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    out += (char)(0xE0 | (cp >> 12));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  } else {
    out += (char)(0xF0 | (cp >> 18));
    out += (char)(0x80 | ((cp >> 12) & 0x3F));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  }
}

String decodeEntities(const String &s) {
  if (s.indexOf('&') < 0) return s;
  String out;
  out.reserve(s.length());
  for (unsigned i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c != '&') {
      out += c;
      continue;
    }
    int end = s.indexOf(';', i);
    if (end < 0 || end - i > 10) {
      out += c;
      continue;
    }
    String ent = s.substring(i + 1, end);
    if (ent == "amp") out += '&';
    else if (ent == "lt") out += '<';
    else if (ent == "gt") out += '>';
    else if (ent == "quot") out += '"';
    else if (ent == "apos") out += '\'';
    else if (ent.startsWith("#x") || ent.startsWith("#X")) appendUtf8(out, strtoul(ent.c_str() + 2, nullptr, 16));
    else if (ent.startsWith("#")) appendUtf8(out, strtoul(ent.c_str() + 1, nullptr, 10));
    else {
      out += c;
      continue;
    }
    i = end;
  }
  return out;
}

static String attr(const String &tag, const char *name) {
  String key = String(name) + "=";
  int p = tag.indexOf(key);
  while (p > 0 && !isspace((unsigned char)tag[p - 1])) p = tag.indexOf(key, p + 1);
  if (p < 0) return "";
  p += key.length();
  if (p >= (int)tag.length()) return "";
  char q = tag[p];
  if (q != '"' && q != '\'') return "";
  int e = tag.indexOf(q, p + 1);
  if (e < 0) return "";
  return decodeEntities(tag.substring(p + 1, e));
}

void RssParser::reset() {
  channelTitle = "";
  channelImage = "";
  inImage = false;
  count = 0;
  mode = Mode::Text;
  tag = text = capture = "";
  inItem = false;
  win = 0;
  cur = Episode();
}

void RssParser::endText() {
  if (capture.isEmpty()) return;
  String v = decodeEntities(text);
  v.trim();
  if (inItem) {
    if (capture == "title") cur.title = v;
    else if (capture == "pubDate") cur.date = v;
    else if (capture == "itunes:duration") cur.duration = v;
  } else if (capture == "url" && inImage) {
    if (channelImage.isEmpty()) channelImage = v;
  } else if (capture == "title" && !inImage && channelTitle.isEmpty()) {
    channelTitle = v;
  }
  capture = "";
  text = "";
}

void RssParser::onTag() {
  // tag = contenu entre < et > (sans les chevrons)
  if (tag.startsWith("?") || tag.startsWith("!")) return;
  bool closing = tag.startsWith("/");
  bool selfClosing = tag.endsWith("/");
  int sp = 0;
  while (sp < (int)tag.length() && !isspace((unsigned char)tag[sp]) && tag[sp] != '/' ) sp++;
  if (closing) {
    sp = 1;
    while (sp < (int)tag.length() && !isspace((unsigned char)tag[sp])) sp++;
  }
  String name = closing ? tag.substring(1, sp) : tag.substring(0, sp);

  if (closing) {
    if (name == capture) endText();
    if (name == "image") inImage = false;
    if (name == "item" && inItem) {
      inItem = false;
      if (cur.url.length() && count < MAX_EPISODES) episodes[count++] = cur;
      cur = Episode();
    }
    return;
  }
  if (name == "item") {
    inItem = true;
    cur = Episode();
    return;
  }
  if (name == "itunes:image" && !inItem) {
    String href = attr(tag, "href");
    if (href.length()) channelImage = href;  // prioritaire sur <image><url>
    return;
  }
  if (name == "enclosure" && inItem) {
    String type = attr(tag, "type");
    if (cur.url.isEmpty() && (type.isEmpty() || type.startsWith("audio"))) cur.url = attr(tag, "url");
    return;
  }
  if (selfClosing) return;
  if (name == "image" && !inItem) {
    inImage = true;
    return;
  }
  if ((name == "url" && inImage) || name == "title" || (inItem && (name == "pubDate" || name == "itunes:duration"))) {
    capture = name;
    text = "";
  }
}

void RssParser::feed(char c) {
  switch (mode) {
    case Mode::Text:
      if (c == '<') {
        mode = Mode::Tag;
        tag = "";
      } else if (capture.length() && text.length() < MAX_TEXT) {
        text += c;
      }
      break;
    case Mode::Tag:
      if (c == '>') {
        mode = Mode::Text;
        onTag();
      } else {
        if (tag.length() < MAX_TAG) tag += c;
        if (tag == "![CDATA[") {
          mode = Mode::Cdata;
          win = 0;
        } else if (tag == "!--") {
          mode = Mode::Comment;
          win = 0;
        }
      }
      break;
    case Mode::Cdata:
      win = (win << 8) | (uint8_t)c;
      if ((win & 0xFFFFFF) == END_CDATA) {
        mode = Mode::Text;
        if (capture.length() && text.endsWith("]]")) text.remove(text.length() - 2);
      } else if (capture.length() && text.length() < MAX_TEXT) {
        text += c;
      }
      break;
    case Mode::Comment:
      win = (win << 8) | (uint8_t)c;
      if ((win & 0xFFFFFF) == END_COMMENT) mode = Mode::Text;
      break;
  }
}

#ifndef PODCASTS_NO_NETWORK
// ---------------------------------------------------------------------------
// Téléchargement et cache
// ---------------------------------------------------------------------------

enum class State : uint8_t { Idle, Loading, Ok, Error };

static std::mutex mtx;
static State state = State::Idle;
static String cachedUrl;
static uint32_t fetchedAt = 0;
static String error;
static RssParser *result = nullptr;  // en PSRAM
static TaskHandle_t task = nullptr;
static const uint32_t CACHE_MS = 30 * 60 * 1000;

struct Job {
  String url;
};

// Note la pochette trouvée dans le flux pour les podcasts qui n'ont pas encore d'icône.
static void rememberIcon(const String &url, const String &image) {
  bool changed = false;
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    for (auto &prof : config.profiles)
      for (auto &pc : prof.podcasts)
        if (pc.url == url && pc.icon.isEmpty()) {
          pc.icon = image;
          changed = true;
        }
  }
  if (changed) {
    Config::save();
    log_i("Pochette enregistrée : %s", image.c_str());
  }
}

static void fetchTask(void *arg) {
  Job *job = static_cast<Job *>(arg);
  RssParser *p = new RssParser();
  String err;

  {
    NetworkClientSecure client;
    client.setInsecure();  // flux public en lecture seule : pas de vérification de certificat
    HTTPClient http;
    http.useHTTP10(true);  // pas de « chunked » : on lit le corps tel quel
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setUserAgent("DuskDawnRadio/1.0");
    http.setTimeout(10000);
    bool ok = job->url.startsWith("https") ? http.begin(client, job->url) : http.begin(job->url);
    if (!ok) {
      err = "URL invalide";
    } else {
      int code = http.GET();
      if (code != HTTP_CODE_OK) {
        char tlsErr[100] = "";
        int tls = client.lastError(tlsErr, sizeof(tlsErr));
        if (tls == -0x7F00) {  // MBEDTLS_ERR_SSL_ALLOC_FAILED
          err = "Mémoire insuffisante pour la connexion sécurisée";
        } else if (tls != 0) {
          err = String("Connexion sécurisée refusée (") + tlsErr + ")";
        } else {
          err = code == HTTPC_ERROR_CONNECTION_REFUSED ? String("Serveur injoignable (DNS ou réseau)")
                : code < 0                         ? HTTPClient::errorToString(code)
                                                   : "HTTP " + String(code);
        }
        if (code < 0)
          log_w("RAM interne libre %u octets (plus gros bloc %u), PSRAM libre %u", heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
      } else {
        WiFiClient *s = http.getStreamPtr();
        uint8_t buf[512];
        uint32_t last = millis();
        int remaining = http.getSize();  // -1 si inconnue
        while (!p->full() && (s->connected() || s->available()) && remaining != 0) {
          int n = s->read(buf, sizeof(buf));
          if (n > 0) {
            for (int i = 0; i < n && !p->full(); i++) p->feed((char)buf[i]);
            if (remaining > 0) remaining -= n;
            last = millis();
          } else {
            if (millis() - last > 10000) break;
            delay(5);
          }
        }
        if (p->count == 0) err = "Aucun épisode trouvé dans ce flux";
      }
      http.end();
    }
  }

  {
    std::lock_guard<std::mutex> l(mtx);
    delete result;
    result = p;
    cachedUrl = job->url;
    fetchedAt = millis();
    error = err;
    state = err.isEmpty() ? State::Ok : State::Error;
    task = nullptr;
  }
  log_i("Podcast '%s' : %d épisodes %s", job->url.c_str(), p->count, err.c_str());
  if (err.isEmpty() && p->channelImage.length()) rememberIcon(job->url, p->channelImage);
  delete job;
  vTaskDelete(nullptr);
}

String urlOf(int profile, int index) {
  std::lock_guard<std::recursive_mutex> l(configMutex);
  if (profile < 0 || profile >= (int)config.profiles.size()) return "";
  const Profile &p = config.profiles[profile];
  if (index < 0 || index >= (int)p.podcasts.size()) return "";
  return p.podcasts[index].url;
}

void request(const String &url, bool force) {
  if (url.isEmpty()) return;
  std::lock_guard<std::mutex> l(mtx);
  if (task) return;  // un seul téléchargement à la fois
  bool fresh = cachedUrl == url && state == State::Ok && millis() - fetchedAt < CACHE_MS;
  if (fresh && !force) return;
  // Après un échec, on attend 30 s avant de réessayer le même flux (sauf « Actualiser »).
  if (!force && cachedUrl == url && state == State::Error && millis() - fetchedAt < 30000) return;
  cachedUrl = url;
  if (WiFi.status() != WL_CONNECTED) {
    state = State::Error;
    error = "Pas de connexion WiFi";
    fetchedAt = millis();
    return;
  }
  state = State::Loading;
  Job *job = new Job{url};
  if (xTaskCreatePinnedToCore(fetchTask, "rss", 12288, job, 1, &task, 0) != pdPASS) {
    delete job;
    task = nullptr;
    state = State::Error;
    error = "Mémoire insuffisante";
  }
}

void toJson(const String &url, JsonDocument &doc) {
  std::lock_guard<std::mutex> l(mtx);
  const char *names[] = {"idle", "loading", "ok", "error"};
  if (url.isEmpty() || cachedUrl != url) {
    doc["state"] = "idle";
    return;
  }
  doc["state"] = names[(int)state];
  if (state == State::Error) doc["error"] = error;
  if (!result || state == State::Loading) return;
  doc["title"] = result->channelTitle;
  if (result->channelImage.length()) doc["image"] = result->channelImage;
  JsonArray arr = doc["episodes"].to<JsonArray>();
  for (int i = 0; i < result->count; i++) {
    JsonObject o = arr.add<JsonObject>();
    o["title"] = result->episodes[i].title;
    o["date"] = result->episodes[i].date;
    o["duration"] = result->episodes[i].duration;
  }
}

bool episode(const String &url, int ep, Episode &out) {
  std::lock_guard<std::mutex> l(mtx);
  if (url.isEmpty() || cachedUrl != url || !result || state != State::Ok || ep < 0 || ep >= result->count) return false;
  out = result->episodes[ep];
  return true;
}
#endif

}  // namespace Podcasts
