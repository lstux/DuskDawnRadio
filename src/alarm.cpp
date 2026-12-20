#include "alarm.h"

#include <LittleFS.h>
#include <time.h>

#include <mutex>

#include "clock.h"
#include "config.h"
#include "light.h"
#include "player.h"
#include "podcasts.h"

namespace Alarm {

static const char *BIP_PATH = "/bip.wav";
static const uint32_t FALLBACK_AFTER_MS = 20000;  // flux muet après 20 s : sonnerie de secours
static const uint8_t START_VOLUME = 3;

static std::recursive_mutex mtx;
static State state = State::Idle;
static int curProfile = -1;
static int current = -1;  // index du réveil dans les réveils du profil, -1 pour un essai
static AlarmSetting cur;
static uint32_t sunriseStartMs = 0, sunriseDurMs = 0;
static uint32_t ringStartMs = 0, snoozeUntilMs = 0;
static bool usingFallback = false;
static bool waitingEpisode = false;
static uint8_t lastVolume = 255;
static long lastMinute = -1;

static bool sunset = false;
static uint32_t sunsetStartMs = 0, sunsetDurMs = 0;
static uint32_t sunsetColor = 0;
static uint8_t sunsetVolume = 0;

// --- Sonnerie de secours : bips générés une fois dans LittleFS (marche sans Internet) ---
static void writeLe(File &f, uint32_t v, int bytes) {
  for (int i = 0; i < bytes; i++) f.write((uint8_t)(v >> (8 * i)));
}

static void ensureBip() {
  if (LittleFS.exists(BIP_PATH)) return;
  const uint32_t rate = 16000;
  const uint32_t samples = rate * 3 / 2;  // 1,5 s : 4 bips puis un silence
  File f = LittleFS.open(BIP_PATH, "w");
  if (!f) return;
  f.write((const uint8_t *)"RIFF", 4);
  writeLe(f, 36 + samples * 2, 4);
  f.write((const uint8_t *)"WAVEfmt ", 8);
  writeLe(f, 16, 4);
  writeLe(f, 1, 2);  // PCM
  writeLe(f, 1, 2);  // mono
  writeLe(f, rate, 4);
  writeLe(f, rate * 2, 4);
  writeLe(f, 2, 2);
  writeLe(f, 16, 2);
  f.write((const uint8_t *)"data", 4);
  writeLe(f, samples * 2, 4);
  const uint32_t period = rate / 5;          // un bip toutes les 200 ms
  const uint32_t beepLen = rate * 12 / 100;  // de 120 ms
  int16_t buf[200];
  for (uint32_t i = 0; i < samples; i += 200) {
    for (int k = 0; k < 200; k++) {
      uint32_t n = i + k, pos = n % period;
      bool on = n < period * 4 && pos < beepLen;
      float env = min(1.0f, min(pos, beepLen - pos) / 80.0f);  // fondu de 5 ms : pas de clic
      buf[k] = on ? (int16_t)(12000 * env * sinf(2 * PI * 1000 * n / rate)) : 0;
    }
    f.write((const uint8_t *)buf, sizeof(buf));
  }
  f.close();
  log_i("Sonnerie de secours créée");
}

// --- Outils ---
static int dayBit(const struct tm &t) { return (t.tm_wday + 6) % 7; }  // lundi = 0

static bool matches(const AlarmSetting &a, const struct tm &t) {
  if (!a.enabled || a.hour != t.tm_hour || a.minute != t.tm_min) return false;
  return a.days == 0 || (a.days & (1 << dayBit(t)));
}

static int sourceIndex(const String &src, const char *prefix) {
  if (!src.startsWith(prefix)) return -1;
  return src.substring(strlen(prefix)).toInt();
}

static void startAudio() {
  usingFallback = false;
  waitingEpisode = false;
  lastVolume = START_VOLUME;
  Player::setVolume(START_VOLUME, false);
  int radio = sourceIndex(cur.source, "radio:");
  int pod = sourceIndex(cur.source, "podcast:");
  bool hasStations;
  {
    std::lock_guard<std::recursive_mutex> lc(configMutex);
    hasStations = !Config::profile(curProfile).stations.empty();
  }
  if (radio >= 0 && hasStations) {
    Player::playStation(curProfile, radio);
  } else if (pod >= 0 && Podcasts::urlOf(curProfile, pod).length()) {
    Podcasts::Episode ep;
    if (Podcasts::episode(Podcasts::urlOf(curProfile, pod), 0, ep)) Player::playUrl(ep.url, ep.title, Player::Source::Podcast);
    else waitingEpisode = true;  // flux pas encore lu : on attend un peu, puis secours
  } else {
    usingFallback = true;
    Player::playFile(BIP_PATH, "Réveil", true);
  }
}

static void ring() {
  state = State::Ringing;
  ringStartMs = millis();
  Light::setScene(Light::sunriseColor(1.0f));
  startAudio();
  log_i("Réveil !");
}

static void begin(int profile, int index, const AlarmSetting &a, uint32_t msUntilRing, uint32_t sunriseMs) {
  curProfile = profile;
  current = index;
  cur = a;
  sunset = false;
  int pod = sourceIndex(a.source, "podcast:");
  if (pod >= 0) Podcasts::request(Podcasts::urlOf(profile, pod), true);  // le dernier épisode sera prêt à l'heure
  if (sunriseMs == 0 || msUntilRing == 0) {
    ring();
    return;
  }
  state = State::Sunrise;
  sunriseDurMs = sunriseMs;
  sunriseStartMs = millis() - (sunriseMs - msUntilRing);
  Light::setScene(Light::sunriseColor((float)(sunriseMs - msUntilRing) / sunriseMs));
  log_i("Aurore : réveil dans %lu s", (unsigned long)(msUntilRing / 1000));
}

static void finish(bool keepLight) {
  if (state == State::Ringing || state == State::Snoozed) {
    Player::stop();
  }
  Player::restoreVolume();
  if (keepLight) {
    uint32_t c = Light::shownColor();
    if (c) Light::setLamp(true, c, 255);  // la lampe garde la lumière du réveil
    else Light::clearScene();
  } else {
    Light::clearScene();
  }
  // Réveil ponctuel : désactivé une fois passé.
  if (current >= 0) {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    if (curProfile >= 0 && curProfile < (int)config.profiles.size()) {
      auto &alarms = config.profiles[curProfile].alarms;
      if (current < (int)alarms.size() && alarms[current].days == 0) {
        alarms[current].enabled = false;
        Config::save();
      }
    }
  }
  state = State::Idle;
  current = -1;
}

// --- API ---
void begin() {
  ensureBip();
}

void stop() {
  std::lock_guard<std::recursive_mutex> l(mtx);
  if (state != State::Idle) finish(true);
}

void snooze() {
  std::lock_guard<std::recursive_mutex> l(mtx);
  if (state != State::Ringing) return;
  Player::stop();
  state = State::Snoozed;
  snoozeUntilMs = millis() + config.snoozeMin * 60000UL;
  log_i("Snooze %u min", config.snoozeMin);
}

bool busy() {
  std::lock_guard<std::recursive_mutex> l(mtx);
  return state != State::Idle;
}

void test(uint16_t sunriseSec, int profile, int alarmIndex) {
  std::lock_guard<std::recursive_mutex> l(mtx);
  if (state != State::Idle) finish(false);
  AlarmSetting a;
  {
    std::lock_guard<std::recursive_mutex> lc(configMutex);
    if (profile < 0 || profile >= (int)config.profiles.size()) profile = Config::activeIndex();
    const auto &alarms = Config::profile(profile).alarms;
    if (alarmIndex >= 0 && alarmIndex < (int)alarms.size()) a = alarms[alarmIndex];
  }
  begin(profile, -1, a, sunriseSec * 1000UL, sunriseSec * 1000UL);
}

void startSunset(uint8_t minutes) {
  std::lock_guard<std::recursive_mutex> l(mtx);
  if (state != State::Idle) return;
  if (!minutes) minutes = config.sunsetMin;
  Player::Status ps = Player::status();
  sunset = true;
  sunsetStartMs = millis();
  sunsetDurMs = minutes * 60000UL;
  sunsetColor = Light::isOn() && Light::shownColor() ? Light::shownColor() : 0xB4500A;  // ambre si lampe éteinte
  sunsetVolume = ps.active ? ps.volume : 0;
  Light::setScene(sunsetColor);
  log_i("Crépuscule : %u min", minutes);
}

void cancelSunset() {
  std::lock_guard<std::recursive_mutex> l(mtx);
  if (!sunset) return;
  sunset = false;
  Player::restoreVolume();
  if (Light::sceneActive()) Light::setLamp(true, sunsetColor, 255);
}

bool sunsetActive() { return sunset; }

bool onKey(bool isStopKey) {
  std::lock_guard<std::recursive_mutex> l(mtx);
  switch (state) {
    case State::Ringing:
      if (isStopKey) stop();
      else snooze();
      return true;
    case State::Snoozed:
      if (isStopKey) stop();
      return true;
    case State::Sunrise:
      if (isStopKey) {
        stop();  // réveillé avant l'heure : on annule
        return true;
      }
      return false;
    default:
      return false;
  }
}

static void checkSchedule() {
  if (!Clock::timeValid()) return;
  time_t now = time(nullptr);
  long minute = now / 60;
  if (minute == lastMinute) return;
  bool first = lastMinute < 0;
  lastMinute = minute;
  if (first || state != State::Idle) return;  // pas de déclenchement rétroactif au démarrage

  time_t minuteStart = minute * 60;
  std::lock_guard<std::recursive_mutex> lc(configMutex);
  for (int p = 0; p < (int)config.profiles.size(); p++) {
    const auto &alarms = config.profiles[p].alarms;
    for (int i = 0; i < (int)alarms.size(); i++) {
      const AlarmSetting &a = alarms[i];
      time_t ringAt = minuteStart + a.sunrise * 60;  // l'aurore commence « sunrise » minutes avant
      struct tm t;
      localtime_r(&ringAt, &t);
      if (matches(a, t)) {
        uint32_t msUntil = (uint32_t)max<int64_t>(0, (int64_t)(ringAt - now) * 1000);
        begin(p, i, a, msUntil, a.sunrise * 60000UL);
        return;  // un seul réveil à la fois : le premier trouvé
      }
    }
  }
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last < 200) return;
  last = millis();
  std::lock_guard<std::recursive_mutex> l(mtx);

  checkSchedule();
  uint32_t now = millis();

  switch (state) {
    case State::Sunrise: {
      uint32_t el = now - sunriseStartMs;
      if (!Light::sceneActive() && el > 1000) {  // quelqu'un a touché à la lampe : aurore annulée
        finish(false);
        break;
      }
      if (el >= sunriseDurMs) ring();
      else Light::setScene(Light::sunriseColor((float)el / sunriseDurMs));
      break;
    }
    case State::Ringing: {
      uint32_t el = now - ringStartMs;
      if (el > config.alarmTimeoutMin * 60000UL) {
        log_i("Réveil arrêté automatiquement");
        finish(true);
        break;
      }
      // Montée progressive du volume.
      uint32_t ramp = config.rampSec * 1000UL;
      uint8_t v = ramp == 0 || el >= ramp ? cur.volume : START_VOLUME + (uint32_t)(cur.volume - START_VOLUME) * el / ramp;
      if (cur.volume < START_VOLUME) v = cur.volume;
      if (v != lastVolume) {
        lastVolume = v;
        Player::setVolume(v, false);
      }
      if (waitingEpisode) {
        Podcasts::Episode ep;
        int pod = sourceIndex(cur.source, "podcast:");
        if (Podcasts::episode(Podcasts::urlOf(curProfile, pod), 0, ep)) {
          waitingEpisode = false;
          Player::playUrl(ep.url, ep.title, Player::Source::Podcast);
          ringStartMs = now - min<uint32_t>(el, ramp);  // la montée de volume continue
        }
      }
      // Rien ne sort au bout de 20 s (WiFi, flux en panne) : sonnerie de secours.
      if (!usingFallback && el > FALLBACK_AFTER_MS && !Player::status().running) {
        log_w("Flux muet, sonnerie de secours");
        usingFallback = true;
        waitingEpisode = false;
        Player::playFile(BIP_PATH, "Réveil (secours)", true);
      }
      break;
    }
    case State::Snoozed:
      if ((int32_t)(now - snoozeUntilMs) >= 0) ring();
      break;
    default:
      break;
  }

  if (sunset) {
    uint32_t el = now - sunsetStartMs;
    if (!Light::sceneActive()) {  // lampe reprise à la main : on arrête le crépuscule
      sunset = false;
      Player::restoreVolume();
    } else if (el >= sunsetDurMs) {
      sunset = false;
      if (sunsetVolume) Player::stop();
      Player::restoreVolume();
      Light::setLamp(false, Light::color(), Light::level());
      log_i("Crépuscule terminé, bonne nuit");
    } else {
      float k = 1.0f - (float)el / sunsetDurMs;
      float lk = k * k;  // la lumière baisse plus vite au début : l'œil perçoit mieux les faibles niveaux
      uint8_t r = (sunsetColor >> 16) * lk, g = ((sunsetColor >> 8) & 0xFF) * lk, b = (sunsetColor & 0xFF) * lk;
      Light::setScene(((uint32_t)r << 16) | ((uint32_t)g << 8) | b);
      if (sunsetVolume && Player::status().active) {
        uint8_t v = max<int>(1, sunsetVolume * k);
        if (v != lastVolume) {
          lastVolume = v;
          Player::setVolume(v, false);
        }
      }
    }
  }
}

static time_t nextRing(const AlarmSetting &a, time_t now) {
  struct tm t;
  localtime_r(&now, &t);
  for (int d = 0; d < 8; d++) {
    struct tm c = t;
    c.tm_mday += d;
    c.tm_hour = a.hour;
    c.tm_min = a.minute;
    c.tm_sec = 0;
    c.tm_isdst = -1;
    time_t when = mktime(&c);
    if (when <= now) continue;
    struct tm w;
    localtime_r(&when, &w);
    if (a.days == 0 || (a.days & (1 << dayBit(w)))) return when;
  }
  return 0;
}

void statusJson(JsonObject obj) {
  std::lock_guard<std::recursive_mutex> l(mtx);
  const char *names[] = {"idle", "sunrise", "ringing", "snoozed"};
  obj["state"] = names[(int)state];
  obj["index"] = current;
  obj["profile"] = curProfile;
  if (state == State::Snoozed) obj["snoozeLeft"] = (int32_t)(snoozeUntilMs - millis()) / 1000;
  if (state == State::Sunrise) obj["ringIn"] = (int32_t)(sunriseStartMs + sunriseDurMs - millis()) / 1000;
  obj["sunset"] = sunset;
  if (sunset) obj["sunsetLeft"] = (int32_t)(sunsetStartMs + sunsetDurMs - millis()) / 1000;

  if (!Clock::timeValid()) return;
  time_t now = time(nullptr), best = 0;
  int bestProfile = -1;
  {
    std::lock_guard<std::recursive_mutex> lc(configMutex);
    for (int p = 0; p < (int)config.profiles.size(); p++) {
      for (const auto &a : config.profiles[p].alarms) {
        if (!a.enabled) continue;
        time_t n = nextRing(a, now);
        if (n && (!best || n < best)) {
          best = n;
          bestProfile = p;
        }
      }
    }
    if (best) {
      obj["next"] = (uint32_t)best;
      obj["nextProfile"] = config.profiles[bestProfile].name;
    }
  }
}

}  // namespace Alarm
