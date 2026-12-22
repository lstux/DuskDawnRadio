// Tests de l'analyseur RSS des podcasts, sur PC : make -C test/native
#include <cassert>
#include <cstdio>
#include <cstring>

#include "../../src/podcasts.h"

using Podcasts::RssParser;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { printf("ÉCHEC %s:%d : %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static void parse(RssParser &p, const char *xml) {
  p.reset();
  for (const char *c = xml; *c; c++) p.feed(*c);
}

int main() {
  RssParser p;

  parse(p, R"(<?xml version="1.0" encoding="UTF-8"?>
<!-- commentaire avec <item> dedans -->
<rss xmlns:itunes="http://www.itunes.com/dtds/podcast-1.0.dtd" version="2.0">
<channel>
  <title><![CDATA[Les P'tits Bouts & Cie]]></title>
  <image><title>Logo</title></image>
  <item>
    <title>Épisode 2 &amp; fin</title>
    <description><![CDATA[<p>Du <b>HTML</b> ici</p> <title>piège</title>]]></description>
    <enclosure url="https://exemple.fr/ep2.mp3?a=1&amp;b=2" length="123" type="audio/mpeg"/>
    <pubDate>Sat, 19 Dec 2026 06:00:00 +0100</pubDate>
    <itunes:duration>00:52:10</itunes:duration>
  </item>
  <item>
    <title>Sans audio</title>
    <enclosure url="https://exemple.fr/image.jpg" type="image/jpeg" />
  </item>
  <item><title>Épisode 1 &#233;t&#xE9;</title><enclosure type='audio/mpeg' url='http://exemple.fr/ep1.mp3'/></item>
</channel></rss>)");

  CHECK(p.channelTitle == "Les P'tits Bouts & Cie");
  CHECK(p.channelImage == "");
  CHECK(p.count == 2);
  CHECK(p.episodes[0].title == "Épisode 2 & fin");
  CHECK(p.episodes[0].url == "https://exemple.fr/ep2.mp3?a=1&b=2");
  CHECK(p.episodes[0].date == "Sat, 19 Dec 2026 06:00:00 +0100");
  CHECK(p.episodes[0].duration == "00:52:10");
  CHECK(p.episodes[1].title == "Épisode 1 été");
  CHECK(p.episodes[1].url == "http://exemple.fr/ep1.mp3");

  // Pochette : <image><url>, remplacée par <itunes:image>, sans confusion avec celle d'un épisode
  parse(p, R"(<rss><channel><title>Chaîne</title>
<image><url>https://exemple.fr/logo.png</url><title>Pas le titre</title></image>
<item><title>A</title><itunes:image href="https://exemple.fr/ep.jpg"/><enclosure url="https://exemple.fr/a.mp3"/></item>
</channel></rss>)");
  CHECK(p.channelTitle == "Chaîne");
  CHECK(p.channelImage == "https://exemple.fr/logo.png");
  parse(p, R"(<rss><channel><title>Chaîne</title><itunes:image href="https://exemple.fr/carre.jpg?a=1&amp;b=2" />
<image><url>https://exemple.fr/logo.png</url></image><item><title>A</title></item></channel></rss>)");
  CHECK(p.channelImage == "https://exemple.fr/carre.jpg?a=1&b=2");

  // Plafond du nombre d'épisodes
  std::string big = "<rss><channel><title>Gros</title>";
  for (int i = 0; i < 50; i++) big += "<item><title>E" + std::to_string(i) + "</title><enclosure url=\"u" + std::to_string(i) + "\"/></item>";
  big += "</channel></rss>";
  p.reset();
  for (char c : big) { if (p.full()) break; p.feed(c); }
  CHECK(p.count == Podcasts::MAX_EPISODES);
  CHECK(p.episodes[29].title == "E29");

  CHECK(Podcasts::decodeEntities("a &lt;b&gt; &quot;c&quot; &unknown; &") == "a <b> \"c\" &unknown; &");

  if (failures) { printf("%d test(s) en échec\n", failures); return 1; }
  printf("Analyseur RSS : tous les tests passent\n");
  return 0;
}
