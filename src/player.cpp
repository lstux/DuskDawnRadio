#include "player.h"

#include <Audio.h>
#include <LittleFS.h>
#include <WiFi.h>

#include <mutex>

#include "codec.h"
#include "config.h"
#include "pins.h"

namespace Player {

// Détection casque : sur l'Audio Kit, GPIO39 passe à l'état bas quand un jack est branché.
// Si c'est l'inverse sur ta carte, passe cette valeur à false.
static const bool HEADPHONE_ACTIVE_LOW = true;

enum class CmdType : uint8_t { PlayUrl, PlayFile, Stop, TogglePause, Volume, Seek };

struct Cmd {
  CmdType type;
  int arg = 0;
  Source source = Source::None;
  int profile = -1;
  int station = -1;
  String url;
  String title;
};

static Audio *audio = nullptr;
static QueueHandle_t queue = nullptr;
static std::mutex stMutex;
static Status st;

static uint32_t retryAt = 0;          // reconnexion d'une radio coupée
static uint8_t retryCount = 0;
static uint32_t notRunningSince = 0;
static volatile bool eofFlag = false;
static bool loopFile = false;
static uint32_t volumeChangedAt = 0;  // sauvegarde différée du volume

static void post(Cmd *c) {
  if (!queue || xQueueSend(queue, &c, pdMS_TO_TICKS(100)) != pdTRUE) delete c;
}

// --- Événements de la bibliothèque (appelés depuis la tâche audio) ---

// Messages d'information de la librairie : les répétitions (« syncword found at pos 0 » par
// centaines au démarrage d'un épisode) sont regroupées, et le débit limité à 20 lignes/s.
static void infoLog(const char *msg) {
  static char last[96] = "";
  static uint32_t repeats = 0, windowStart = 0, inWindow = 0, dropped = 0;
  if (strncmp(msg, last, sizeof(last) - 1) == 0) {
    repeats++;
    return;
  }
  if (repeats) log_i("audio: (message précédent répété %u fois)", (unsigned)repeats);
  repeats = 0;
  strlcpy(last, msg, sizeof(last));
  uint32_t now = millis();
  if (now - windowStart > 1000) {
    if (dropped) log_w("audio: %u messages ignorés (trop rapides)", (unsigned)dropped);
    windowStart = now;
    inWindow = dropped = 0;
  }
  if (++inWindow > 20) {
    dropped++;
    return;
  }
  log_i("audio: %s", msg);
}
static void onAudioInfo(Audio::msg_t m) {
  switch (m.e) {
    case Audio::evt_streamtitle: {
      std::lock_guard<std::mutex> l(stMutex);
      st.streamTitle = m.msg ? m.msg : "";
      break;
    }
    case Audio::evt_name: {
      std::lock_guard<std::mutex> l(stMutex);
      if (st.title.isEmpty() && m.msg) st.title = m.msg;
      break;
    }
    case Audio::evt_bitrate: {
      std::lock_guard<std::mutex> l(stMutex);
      st.bitrate = m.msg ? atoi(m.msg) : 0;
      break;
    }
    case Audio::evt_eof:
      eofFlag = true;
      break;
    case Audio::evt_log:
      log_d("audio: %s", m.msg ? m.msg : "");
      break;
    case Audio::evt_info:
      infoLog(m.msg ? m.msg : "");
      break;
    default:
      break;
  }
}

static bool connect(const String &url) {
  if (url.startsWith("/")) {  // fichier local
    bool ok = audio->connecttoFS(LittleFS, url.c_str());
    std::lock_guard<std::mutex> l(stMutex);
    st.error = ok ? "" : "Fichier illisible";
    return ok;
  }
  if (WiFi.status() != WL_CONNECTED) {
    std::lock_guard<std::mutex> l(stMutex);
    st.error = "Pas de connexion WiFi";
    return false;
  }
  bool ok = audio->connecttohost(url.c_str());
  std::lock_guard<std::mutex> l(stMutex);
  st.error = ok ? "" : "Flux injoignable";
  return ok;
}

static void handle(Cmd &c) {
  switch (c.type) {
    case CmdType::PlayFile:
    case CmdType::PlayUrl: {
      audio->stopSong();
      loopFile = c.type == CmdType::PlayFile && c.arg;
      {
        std::lock_guard<std::mutex> l(stMutex);
        st.source = c.source;
        st.station = c.station;
        st.profile = c.profile;
        st.title = c.title;
        st.url = c.url;
        st.streamTitle = "";
        st.bitrate = 0;
        st.active = true;
        st.paused = false;
        st.position = st.duration = 0;
      }
      eofFlag = false;
      retryCount = 0;
      notRunningSince = millis();
      if (!connect(c.url)) retryAt = millis() + 5000;
      else retryAt = 0;
      break;
    }
    case CmdType::Stop: {
      audio->stopSong();
      std::lock_guard<std::mutex> l(stMutex);
      st.active = false;
      st.paused = false;
      st.streamTitle = "";
      st.error = "";
      retryAt = 0;
      break;
    }
    case CmdType::TogglePause: {
      bool active;
      {
        std::lock_guard<std::mutex> l(stMutex);
        active = st.active;
      }
      if (!active) break;
      audio->pauseResume();  // peut rappeler onAudioInfo : ne pas tenir stMutex ici
      std::lock_guard<std::mutex> l(stMutex);
      st.paused = !st.paused;
      break;
    }
    case CmdType::Volume:
      audio->setVolume(c.arg);
      break;
    case CmdType::Seek:
      audio->setTimeOffset(c.arg);
      break;
  }
}

// Surveillance : fin d'épisode, radio coupée à reconnecter.
static uint32_t runningSince = 0;

static void supervise() {
  bool running = audio->isRunning();
  Status s;
  {
    std::lock_guard<std::mutex> l(stMutex);
    st.running = running && !st.paused;
    if (running) {
      st.codec = audio->getCodecname();
      if (st.source == Source::Podcast) {
        st.position = audio->getAudioCurrentTime();
        st.duration = audio->getAudioFileDuration();
      }
    }
    s = st;
  }
  if (!s.active || s.paused) return;

  if (eofFlag && s.source == Source::File && loopFile) {
    eofFlag = false;
    connect(s.url);  // sonnerie en boucle
    return;
  }
  if (eofFlag && (s.source == Source::Podcast || s.source == Source::File)) {
    eofFlag = false;
    std::lock_guard<std::mutex> l(stMutex);
    st.active = false;
    return;
  }
  if (s.source == Source::File) return;  // pas de reconnexion pour un fichier

  uint32_t now = millis();
  if (running) {
    notRunningSince = 0;
    // Le compteur d'essais ne repart à zéro qu'après 30 s de lecture continue : un flux qui
    // se connecte puis tombe aussitôt (épisode illisible) n'est pas relancé sans fin.
    if (!runningSince) runningSince = now;
    if (retryCount && now - runningSince > 30000) retryCount = 0;
    return;
  }
  runningSince = 0;
  if (s.source == Source::Podcast && retryCount >= 4) {
    log_e("Épisode illisible après %u essais, abandon", retryCount);
    std::lock_guard<std::mutex> l(stMutex);
    st.active = false;
    st.error = "Épisode illisible";
    retryCount = 0;
    return;
  }
  if (!notRunningSince) notRunningSince = now;
  if (!retryAt && now - notRunningSince > 3000) {
    // Coupure du flux : 5 s, 10 s, 20 s... jusqu'à 2 min entre deux essais.
    retryAt = now + min<uint32_t>(5000u << min<uint8_t>(retryCount, 5), 120000);
  }
  if (retryAt && (int32_t)(now - retryAt) >= 0) {
    retryCount++;
    log_w("Reconnexion au flux (essai %u)", retryCount);
    notRunningSince = now;
    retryAt = connect(s.url) ? 0 : now + min<uint32_t>(5000u << min<uint8_t>(retryCount, 5), 120000);
  }
}

static void audioTask(void *) {
  uint32_t lastSupervise = 0;
  for (;;) {
    Cmd *c;
    while (xQueueReceive(queue, &c, 0) == pdTRUE) {
      handle(*c);
      delete c;
    }
    audio->loop();
    if (millis() - lastSupervise > 250) {
      lastSupervise = millis();
      supervise();
      if (audio->isRunning()) Codec::setSampleRate(audio->getSampleRate());
    }
    vTaskDelay(1);
  }
}

void begin() {
  pinMode(PIN_AMP_ENABLE, OUTPUT);
  digitalWrite(PIN_AMP_ENABLE, LOW);
  pinMode(PIN_HEADPHONE_DETECT, INPUT);

  Codec::begin();

  Audio::audio_info_callback = onAudioInfo;
  audio = new Audio();
  audio->setPinout(PIN_I2S_BCLK, Codec::lrckPin(), Codec::doutPin(), PIN_I2S_MCLK);
  log_i("I2S : codec %s, BCLK %d, LRCK %d, DOUT %d, MCLK %d", Codec::name(), PIN_I2S_BCLK, Codec::lrckPin(), Codec::doutPin(),
        PIN_I2S_MCLK);
  audio->setVolumeSteps(100);
  audio->setConnectionTimeout(5000, 8000);
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    st.volume = config.volume;
  }
  audio->setVolume(st.volume);

  queue = xQueueCreate(8, sizeof(Cmd *));
  // Cœur 1 (celui de loop()), priorité au-dessus de loop() pour que le son ne hache pas.
  xTaskCreatePinnedToCore(audioTask, "audio", 12288, nullptr, 3, nullptr, 1);
  log_i("Lecteur prêt (ESP32-audioI2S %s)", audio->getVersion());
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last < 100) return;
  last = millis();

  // Ampli des haut-parleurs : seulement pendant la lecture, et pas si un casque est branché.
  bool headphone = (digitalRead(PIN_HEADPHONE_DETECT) == LOW) == HEADPHONE_ACTIVE_LOW;
  bool running;
  {
    std::lock_guard<std::mutex> l(stMutex);
    running = st.active;
  }
  digitalWrite(PIN_AMP_ENABLE, running && !headphone ? HIGH : LOW);

  if (volumeChangedAt && millis() - volumeChangedAt > 5000) {
    volumeChangedAt = 0;
    Config::save();
  }
}

void playStation(int index) {
  int p;
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    p = Config::activeIndex();
  }
  playStation(p, index);
}

void playStation(int profile, int index) {
  Cmd *c = new Cmd{CmdType::PlayUrl};
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    if (profile < 0 || profile >= (int)config.profiles.size()) profile = Config::activeIndex();
    Profile &pr = Config::profile(profile);
    if (pr.stations.empty()) {
      delete c;
      return;
    }
    int n = pr.stations.size();
    index = ((index % n) + n) % n;
    c->url = pr.stations[index].url;
    c->title = pr.stations[index].name;
    if (pr.lastStation != index) {
      pr.lastStation = index;
      volumeChangedAt = millis();  // sauvegarde différée de la dernière station
    }
  }
  c->source = Source::Radio;
  c->profile = profile;
  c->station = index;
  post(c);
}

void playUrl(const String &url, const String &title, Source src) {
  Cmd *c = new Cmd{CmdType::PlayUrl};
  c->url = url;
  c->title = title;
  c->source = src;
  post(c);
}

void stop() { post(new Cmd{CmdType::Stop}); }
void togglePause() { post(new Cmd{CmdType::TogglePause}); }

void togglePlay() {
  Status s = status();
  if (s.active) {
    stop();
  } else {
    int idx;
    {
      std::lock_guard<std::recursive_mutex> l(configMutex);
      idx = Config::profile().lastStation;
    }
    playStation(idx);
  }
}

static void stepStation(int delta) {
  Status s = status();
  if (s.source == Source::Radio && s.station >= 0) {
    playStation(s.profile, s.station + delta);
    return;
  }
  int idx;
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    idx = Config::profile().lastStation;
  }
  playStation(idx);
}

void nextStation() { stepStation(1); }
void prevStation() { stepStation(-1); }

void playFile(const char *path, const String &title, bool loop) {
  Cmd *c = new Cmd{CmdType::PlayFile};
  c->url = path;
  c->title = title;
  c->source = Source::File;
  c->arg = loop;
  post(c);
}

void restoreVolume() {
  uint8_t v;
  {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    v = config.volume;
  }
  setVolume(v, false);
}

void setVolume(uint8_t v, bool persist) {
  v = min<uint8_t>(v, 100);
  {
    std::lock_guard<std::mutex> l(stMutex);
    st.volume = v;
  }
  if (persist) {
    std::lock_guard<std::recursive_mutex> l(configMutex);
    config.volume = v;
    volumeChangedAt = millis();
  }
  Cmd *c = new Cmd{CmdType::Volume};
  c->arg = v;
  post(c);
}

void volumeStep(int delta) {
  int v;
  {
    std::lock_guard<std::mutex> l(stMutex);
    v = st.volume;
  }
  setVolume(constrain(v + delta, 0, 100));
}

void seek(int deltaSec) {
  Cmd *c = new Cmd{CmdType::Seek};
  c->arg = deltaSec;
  post(c);
}

Status status() {
  std::lock_guard<std::mutex> l(stMutex);
  return st;
}

const char *sourceName(Source s) {
  switch (s) {
    case Source::Radio: return "radio";
    case Source::Podcast: return "podcast";
    case Source::File: return "file";
    default: return "none";
  }
}

}  // namespace Player
