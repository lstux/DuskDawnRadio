#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Podcasts : lecture d'un flux RSS (en streaming, sans le charger en entier)
// et liste des derniers épisodes. Le téléchargement tourne dans une tâche à part.
namespace Podcasts {

static const int MAX_EPISODES = 30;

struct Episode {
  String title;
  String url;       // fichier audio (enclosure)
  String date;      // pubDate brute
  String duration;  // itunes:duration brute
};

// Lance (si besoin) la lecture du flux RSS `url` (un seul flux en cache à la fois).
// force = true pour relire même si le cache est récent.
void request(const String &url, bool force = false);

// Remplit `doc` : état (loading / ok / error / idle), titre, épisodes.
void toJson(const String &url, JsonDocument &doc);

// Renvoie l'épisode `ep` du flux `url` s'il est en cache.
bool episode(const String &url, int ep, Episode &out);

// URL du podcast n° `index` du profil `profile` ("" si absent).
String urlOf(int profile, int index);

// Exposé pour les tests sur PC : analyse un flux RSS octet par octet.
class RssParser {
 public:
  void reset();
  void feed(char c);  // appelle pour chaque octet reçu
  bool full() const { return count >= MAX_EPISODES; }
  String channelTitle;
  String channelImage;  // pochette : <itunes:image href> de préférence, sinon <image><url>
  Episode episodes[MAX_EPISODES];
  int count = 0;

 private:
  enum class Mode : uint8_t { Text, Tag, Cdata, Comment };
  void onTag();
  void endText();
  Mode mode = Mode::Text;
  String tag;
  String text;
  String capture;  // nom de l'élément dont on garde le texte
  bool inItem = false;
  bool inImage = false;  // dans <image> au niveau du <channel>
  uint32_t win = 0;  // 3 derniers octets, pour repérer « ]]> » et « --> »
  Episode cur;
};

String decodeEntities(const String &s);
}  // namespace Podcasts
