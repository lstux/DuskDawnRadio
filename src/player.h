#pragma once
#include <Arduino.h>

// Lecteur audio : webradios et épisodes de podcasts, décodés par ESP32-audioI2S
// dans une tâche dédiée. Les commandes sont mises en file : on peut les appeler
// depuis n'importe quelle tâche (interface web, touches, réveil).
namespace Player {

enum class Source : uint8_t { None, Radio, Podcast, File };

struct Status {
  Source source = Source::None;
  bool active = false;      // une lecture est demandée (même en cours de connexion)
  bool running = false;     // le son sort
  bool paused = false;
  int profile = -1;         // profil de la station en cours
  int station = -1;         // index dans les stations de ce profil (radio)
  String title;             // nom de la station ou titre de l'épisode
  String streamTitle;       // titre diffusé par la radio (ICY)
  String error;
  uint32_t bitrate = 0;
  String codec;
  uint32_t position = 0;    // secondes (podcast)
  uint32_t duration = 0;    // secondes (podcast)
  uint8_t volume = 0;
  String url;
};

void begin();
void loop();  // tâche principale : ampli, sauvegarde du volume

void playStation(int index);               // profil actif
void playStation(int profile, int index);
void playUrl(const String &url, const String &title, Source src = Source::Podcast);
void stop();
void togglePause();
void togglePlay();  // arrête, ou relance la dernière station
void nextStation();
void prevStation();
void playFile(const char *path, const String &title, bool loop);  // fichier LittleFS (sonnerie de secours)
void setVolume(uint8_t v, bool persist = true);  // 0-100 ; persist = false pour une montée temporaire (réveil)
void restoreVolume();                            // revient au volume enregistré
void volumeStep(int delta);
void seek(int deltaSec);    // podcasts uniquement

Status status();
const char *sourceName(Source s);
}  // namespace Player
