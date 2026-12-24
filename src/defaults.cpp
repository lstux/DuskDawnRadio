// Collection par défaut : un profil par membre de la famille (profil-1 : électro/dub, sciences ;
// profil-2 : chanson française, Nova, culture ; profil-3 : podcasts pour enfants). Tout reste modifiable dans l'interface web.
// Flux Radio France : icecast.radiofrance.fr (MP3 128 kb/s). Podcasts : flux RSS publics de Radio France.
#include "config.h"

namespace {
const char *RF_PODCAST = "https://radiofrance-podcast.net/podcast09/podcast_";

Podcast rf(const char *name, const char *id) { return {name, String(RF_PODCAST) + id + ".xml"}; }

AlarmSetting alarm(uint8_t h, uint8_t m, const char *source, uint8_t volume) {
  AlarmSetting a;
  a.enabled = false;  // prêts à activer
  a.hour = h;
  a.minute = m;
  a.source = source;
  a.volume = volume;
  return a;
}
}  // namespace

void defaultProfiles(std::vector<Profile> &out) {
  out.clear();

  Profile eric;
  eric.name = "profil-1";
  eric.stations = {
      {"FIP Électro", "http://icecast.radiofrance.fr/fipelectro-midfi.mp3"},
      {"FIP Reggae (dub, ragga)", "http://icecast.radiofrance.fr/fipreggae-midfi.mp3"},
      {"FIP Groove", "http://icecast.radiofrance.fr/fipgroove-midfi.mp3"},
      {"Ganorium (trance)", "https://stream.ganorium.com"},
      {"Radio Nova", "http://novazz.ice.infomaniak.ch/novazz-128.mp3"},
      {"franceinfo", "http://icecast.radiofrance.fr/franceinfo-midfi.mp3"},
      {"France Culture", "http://icecast.radiofrance.fr/franceculture-midfi.mp3"},
      {"ici Isère", "http://icecast.radiofrance.fr/fbisere-midfi.mp3"},
  };
  eric.podcasts = {
      rf("La Science, CQFD", "423b51d8-3f44-4b9a-b906-e0d14bdf0516"),
      rf("La Terre au carré", "5e238698-941a-4afc-8883-dbecfda89821"),
      rf("Sciences chrono", "117ba5cb-7234-4a65-b5a6-c5995d5fa9d6"),
      rf("Le Cours de l'histoire", "c951e8a9-6121-4400-a3ef-5f9c958d36c3"),
      rf("Very Good Trip", "2878dd21-967f-45d9-be44-269ec276df92"),
      rf("Cybernation", "e64bf17b-a23b-4dd7-98d9-8dfbccc45c4c"),  // thriller de France Inter (2026)
  };
  eric.alarms = {alarm(7, 0, "radio:5", 35)};  // franceinfo en semaine
  out.push_back(eric);

  Profile elle;
  elle.name = "profil-2";
  elle.stations = {
      {"Radio Nova", "http://novazz.ice.infomaniak.ch/novazz-128.mp3"},
      {"ici Chanson française", "https://icecast.radiofrance.fr/fbchansonfrancaise-hifi.aac"},
      {"Chante France", "https://chantefrance.ice.infomaniak.ch/chantefrance-128.mp3"},
      {"FIP", "http://icecast.radiofrance.fr/fip-midfi.mp3"},
      {"FIP Pop", "http://icecast.radiofrance.fr/fippop-midfi.mp3"},
      {"France Inter", "http://icecast.radiofrance.fr/franceinter-midfi.mp3"},
      {"ici Isère", "http://icecast.radiofrance.fr/fbisere-midfi.mp3"},
  };
  elle.podcasts = {
      rf("Grand bien vous fasse !", "194ca105-7251-497d-b77e-857503381f5c"),
      rf("Le Cours de l'histoire", "c951e8a9-6121-4400-a3ef-5f9c958d36c3"),
      rf("Very Good Trip", "2878dd21-967f-45d9-be44-269ec276df92"),
      rf("Cybernation", "e64bf17b-a23b-4dd7-98d9-8dfbccc45c4c"),  // thriller de France Inter (2026)
  };
  elle.alarms = {alarm(7, 0, "radio:0", 30)};
  out.push_back(elle);

  Profile fils;
  fils.name = "profil-3";
  fils.stations = {
      {"FIP", "http://icecast.radiofrance.fr/fip-midfi.mp3"},
      {"France Inter", "http://icecast.radiofrance.fr/franceinter-midfi.mp3"},
  };
  fils.podcasts = {
      rf("Bestioles", "a80ecbd5-df3d-4c9d-bee7-4e3d9efc1974"),
      rf("Les aventures du professeur Caillou", "9cfc0cf4-6d0d-4ffa-a327-0c099c366d3c"),
      rf("Les Odyssées", "c361798b-d6e3-4282-ba0a-ebb051b9e424"),
      rf("Les P'tits Bateaux", "3d680a63-ec3d-11e1-a7b7-782bcb76618d"),
      rf("Salut l'info !", "9f5486b0-38b5-4544-bf49-e24b18bd022c"),
  };
  AlarmSetting a = alarm(7, 15, "podcast:0", 25);  // dernier épisode de Bestioles
  fils.alarms = {a};
  out.push_back(fils);
}

// Ajouts à la collection après coup : proposés aussi aux cartes déjà configurées, sans toucher au reste.
// Chaque entrée : version de la collection, n° du profil, podcast. Augmenter COLLECTION_VERSION à chaque ajout.
extern const uint8_t COLLECTION_VERSION = 2;

bool applyCollectionUpdates(std::vector<Profile> &profiles, uint8_t from) {
  struct Add {
    uint8_t version, profile;
    Podcast podcast;
  };
  const Add adds[] = {
      {2, 0, rf("Cybernation", "e64bf17b-a23b-4dd7-98d9-8dfbccc45c4c")},
  };
  bool changed = false;
  for (const auto &a : adds) {
    if (a.version <= from || a.profile >= profiles.size()) continue;
    auto &list = profiles[a.profile].podcasts;
    bool present = false;
    for (const auto &p : list) present |= p.url == a.podcast.url;
    if (!present && list.size() < 32) {
      list.push_back(a.podcast);
      changed = true;
      log_i("Collection : « %s » ajouté au profil %s", a.podcast.name.c_str(), profiles[a.profile].name.c_str());
    }
  }
  return changed;
}
