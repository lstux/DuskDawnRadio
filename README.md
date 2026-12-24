# DuskDawnRadio

**Page d'installation : https://lstux.github.io/DuskDawnRadio/** (flash depuis Chrome ou Edge, sans rien installer)

Firmware de radio-réveil pour la carte **AI-Thinker ESP32 Audio Kit v2.2** (module ESP32-A1S, codec ES8388, 8 Mo de PSRAM) :
webradios, podcasts, enceinte Bluetooth, réveil avec aurore et crépuscule sur LEDs WS2812B, écran OLED SSD1306 et RTC DS3231.

## État d'avancement

| Étape | Contenu | État |
|---|---|---|
| 1 | Configuration, WiFi (point d'accès + portail captif), interface web, heure NTP + DS3231, lampe LEDs, touches | **fait (v0.1.0)** |
| 2 | Webradios | **fait (v0.2.0)** |
| 2b | Mode enceinte Bluetooth | à faire |
| 3 | Réveil, aurore et crépuscule | **fait (v0.3.0)** |
| 4 | Podcasts (flux RSS) | **fait (v0.2.0)** |
| 4b | Profils et collection familiale | **fait (v0.4.0)** |
| 4c | Journal de debug et mise à jour depuis l'interface web | **fait (v0.5.0)** |
| 4d | Icônes des radios et pochettes des podcasts | **fait (v0.6.0)** |
| 4e | Interface web repensée (téléphone d'abord, lecteur réduit, tuiles) | **fait (v0.7.0)** |
| 5 | Écran OLED | à faire |

## Matériel et câblage

Tout le brochage est dans [`include/pins.h`](include/pins.h).

| Fonction | Broche | Remarque |
|---|---|---|
| I2C externe SDA | IO23 | OLED SSD1306 + DS3231, 2e contrôleur I2C (`Wire1`) |
| I2C externe SCL | IO18 | ne pas appuyer sur KEY4/KEY5 (elles court-circuitent le bus) |
| WS2812B (DIN) | IO22 | la LED D4 de la carte clignote avec |
| Ampli haut-parleurs | IO21 | |
| KEY1 / KEY2 / KEY3 / KEY6 | 36 / 13 / 19 / 5 | KEY2 demande le DIP switch 1 sur ON |

**DIP switches** : 1 et 3 sur ON, 2, 4 et 5 sur OFF (KEY2 + carte SD en mode 1 bit).

Les modules OLED et DS3231 se branchent en 3,3 V. Pour les LEDs, alimente le bandeau en 5 V séparément et relie les masses ;
la consommation est plafonnée à 2 A dans `src/light.cpp` (`setMaxPowerInVoltsAndMilliamps`).

## Installation sans compiler

La page https://lstux.github.io/DuskDawnRadio/ flashe la carte depuis le navigateur (ESP Web Tools) et propose un moniteur série.
Elle est reconstruite par GitHub Actions (`.github/workflows/firmware.yml`) à chaque push sur `main`.
Un tag `vX.Y.Z` crée aussi une release avec l'image complète (`*-factory.bin`, à écrire à l'adresse 0x0).

## Compilation et flash

La version se règle dans [`include/version.h`](include/version.h).

Avec [PlatformIO](https://platformio.org/) (extension VS Code ou ligne de commande) :

```sh
pio run -e updater -t upload   # programme de mise à jour (une fois)
pio run -e audiokit -t upload  # compile et flashe le firmware
pio device monitor       # journal série à 115200 bauds
```

La plateforme utilisée est *pioarduino* (cœur Arduino ESP32 3.3), téléchargée automatiquement au premier build.
L'interface web est intégrée au firmware : pas besoin de flasher de système de fichiers séparé.

Si le flash échoue, maintiens BOOT, appuie sur RST, puis relâche BOOT.

## Mise à jour depuis l'interface web

Depuis la v0.5.0, onglet **Réglages**, carte *Mise à jour du firmware* :

- **Vérifier** compare la version installée à celle publiée sur la page GitHub Pages, puis **Installer** la télécharge ;
- ou bien **Envoyer** un `firmware.bin` compilé soi-même (`.pio/build/audiokit/firmware.bin`).

La mémoire flash (4 Mo) ne peut pas contenir deux copies du firmware. Le nouveau firmware est donc d'abord écrit
sur la **carte SD** (`/update.bin`, DIP 1 et 3 sur ON), puis la carte redémarre sur un petit programme de mise à jour
(partition `updater`, dossier [`updater/`](updater/)) qui vérifie la somme MD5, l'installe et relance la radio.
Les réglages sont conservés. Si la carte s'éteint pendant l'installation, le programme reprend au démarrage suivant.

| Adresse | Contenu |
|---|---|
| 0x1000 | bootloader |
| 0x8000 | table des partitions ([`partitions.csv`](partitions.csv)) |
| 0x10000 | programme de mise à jour (448 Ko) |
| 0x80000 | firmware (3,3 Mo) |
| 0x3D0000 | LittleFS (configuration, 192 Ko) |

**Passage depuis une version 0.4 ou plus ancienne** : la table des partitions change, il faut reflasher une fois
par USB (page de flash) en effaçant la carte. Les réglages (WiFi, profils) sont alors remis à zéro.

## Journal de debug

L'onglet **Journal** affiche en direct les messages du firmware (les mêmes que sur le port série, gardés dans un
tampon de 16 Ko), avec pause, filtre des erreurs, copie et téléchargement, ainsi qu'un tableau d'état
(raison du dernier redémarrage, mémoire, WiFi, DNS…). Pratique pour joindre à un rapport de bug.

## Premier démarrage

1. Sans WiFi configuré, la carte ouvre le point d'accès **RadioReveil-XXXX**, mot de passe **radioreveil**.
2. Connecte ton téléphone : la page de configuration s'ouvre toute seule (sinon, va sur http://192.168.4.1).
3. Onglet **WiFi** : recherche ton réseau, saisis le mot de passe, la carte redémarre et s'y connecte.
4. L'interface est ensuite sur **http://radio-reveil.local** (ou l'IP donnée par ta box / le journal série).

Si le WiFi enregistré est injoignable pendant 20 s, le point d'accès se rouvre, et la carte retente le WiFi toutes les minutes tant que personne n'y est connecté.

## Touches

| Touche | Appui court | Appui long (0,8 s) | Appui très long (8 s) |
|---|---|---|---|
| KEY1 | allume / éteint la lampe | lance / arrête le crépuscule | oublie le WiFi et rouvre le point d'accès |
| KEY2 | lecture / arrêt (reprend la dernière station) | pause | |
| KEY3 | volume - | station précédente | |
| KEY6 | volume + | station suivante | |

Pendant un réveil (aurore, sonnerie ou snooze) : **KEY2 arrête**, les autres touches font **snooze**.

## Profils et collection familiale

Chaque profil a ses propres radios, podcasts et réveils. On choisit le profil en haut de l'interface ;
tous les réveils de tous les profils restent actifs, et le profil choisi sert aux touches de la carte.
Les profils se renomment, s'ajoutent (6 maximum) et se suppriment dans l'onglet Réglages.

Collection par défaut (`src/defaults.cpp`) :

| Profil | Radios | Podcasts |
|---|---|---|
| profil-1 | FIP Électro, FIP Reggae, FIP Groove, Ganorium (trance), Radio Nova, franceinfo, France Culture, ici Isère | La Science CQFD, La Terre au carré, Sciences chrono, Le Cours de l'histoire, Very Good Trip, Cybernation |
| profil-2 | Radio Nova, ici Chanson française, Chante France, FIP, FIP Pop, France Inter, ici Isère | Grand bien vous fasse !, Le Cours de l'histoire, Very Good Trip |
| profil-3 | FIP, France Inter | Bestioles, Les aventures du professeur Caillou, Les Odyssées, Les P'tits Bateaux, Salut l'info ! |

Les ajouts faits plus tard à la collection (par exemple Cybernation en v0.7.0) sont proposés aussi aux cartes déjà
configurées au démarrage suivant, sans toucher au reste (`applyCollectionUpdates` dans `src/defaults.cpp`).

Chaque profil a un réveil d'exemple, désactivé, prêt à régler.

## Réveil, aurore et crépuscule

- Onglet **Réveil** : jusqu'à 8 réveils, chacun avec ses jours (aucun jour coché = une seule fois), son son
  (une webradio, le dernier épisode d'un podcast ou des bips), la durée de l'aurore et le volume final.
- **Aurore** : avant l'heure, le bandeau passe de la nuit au rouge sombre, à l'orangé puis au blanc chaud.
  À l'heure, le son démarre tout bas et monte jusqu'au volume choisi (durée réglable).
- **Secours** : si rien ne sort au bout de 20 s (WiFi coupé, flux en panne), des bips générés dans la carte prennent le relais.
  Le réveil fonctionne sans Internet tant que l'heure est connue (DS3231, ou NTP depuis le démarrage).
- **Snooze** réglable (9 min par défaut), arrêt automatique au bout d'une heure. Après l'arrêt, la lampe reste allumée.
- Toucher à la lampe pendant l'aurore l'annule.
- **Crépuscule** : la lumière baisse jusqu'à s'éteindre (30 min par défaut), la musique en cours baisse avec elle puis s'arrête.
- Bouton « Tester » : aurore accélérée en 1 minute, puis sonnerie.

## Webradios et podcasts

- Onglet **Radios** : lecteur (lecture, pause, stations précédente / suivante, volume) et liste des favoris, modifiable.
  Cinq stations Radio France sont proposées par défaut (flux Icecast MP3). Les flux MP3, AAC, FLAC, Opus, Vorbis et HLS (m3u8) sont acceptés.
- Une radio coupée est reconnectée toute seule (5 s, 10 s, 20 s… jusqu'à 2 min entre deux essais).
- Onglet **Podcasts** : ajoute l'adresse du flux RSS d'une émission, puis choisis un épisode parmi les 30 derniers.
  Pendant un épisode : position, et boutons -30 s / +30 s.
- Le volume et la dernière station sont mémorisés.
- L'ampli des haut-parleurs ne s'allume que pendant la lecture, et reste coupé si un casque est branché
  (si c'est l'inverse sur ta carte, change `HEADPHONE_ACTIVE_LOW` dans `src/player.cpp`).

### Icônes

Chaque radio et chaque podcast peut avoir une icône (champ `icon`, adresse d'une image). La carte ne garde que l'adresse :
c'est le navigateur qui télécharge l'image. Les icônes manquantes sont cherchées automatiquement à l'ouverture de l'interface :

- **podcasts** : la carte lit la pochette dans le flux RSS (`<itunes:image>`, sinon `<image><url>`) et l'enregistre ;
- **radios** : le navigateur interroge l'annuaire libre [Radio Browser](https://www.radio-browser.info/), par adresse du flux puis par nom.

Sans image, l'interface affiche une pastille colorée avec l'initiale. On peut toujours coller une adresse à la main dans « Icône ».

## Heure

- Au démarrage, l'heure est reprise de la DS3231 (stockée en UTC).
- Dès que le WiFi est là, le NTP la corrige et remet la DS3231 à l'heure.
- Sans Internet (point d'accès), le bouton « Régler l'heure depuis ce téléphone » de l'onglet État fait le travail.

## API HTTP

| Méthode | URL | Rôle |
|---|---|---|
| GET | `/api/status` | heure, WiFi, RTC, lampe, mémoire |
| GET / POST | `/api/config` | lit / modifie la configuration (JSON partiel ; `profile` = n° du profil visé par `stations`, `podcasts`, `alarms`, `name` ; `activeProfile`, `addProfile`, `deleteProfile`) |
| GET | `/api/wifi/scan` | réseaux visibles (rappeler tant que `scanning` est vrai) |
| POST | `/api/wifi` | `{"ssid": "...", "pass": "..."}` puis redémarrage |
| POST | `/api/wifi/forget` | efface le WiFi |
| POST | `/api/light` | `{"on": true, "color": "#ff9329", "level": 160}` |
| POST | `/api/player` | `{"action": "station", "profile": 0, "index": 0}`, ou `toggle`, `stop`, `pause`, `next`, `prev`, `volume` / `seek` avec `value`, `url` avec `url` et `title` |
| GET | `/api/podcast?p=0&i=0` | épisodes du podcast n° 0 du profil 0 (`state` = `loading` : redemander ; `&refresh=1` pour relire le flux) |
| POST | `/api/podcast/play` | `{"p": 0, "i": 0, "ep": 3}` |
| POST | `/api/alarm` | `{"action": "stop"}`, `snooze`, `test` (`sec`, `profile`, `index`), `sunset` (`minutes`), `cancelSunset` |
| POST | `/api/time` | `{"epoch": 1766247970}` (UTC) |
| POST | `/api/reboot` | redémarre |
| GET | `/api/log?since=N` | journal depuis la position N (`pos`, `truncated`, `text`) |
| GET | `/api/sysinfo` | version, mémoire, partitions, WiFi, DNS |
| GET / POST | `/api/update` | état de la mise à jour / `{"action": "check"}` ou `install` |
| POST | `/api/update/upload` | envoi d'un `firmware.bin` (multipart), puis installation |

La configuration est stockée dans `/config.json` sur LittleFS.

## Organisation du code

```
include/pins.h     brochage
include/version.h  version du firmware
src/main.cpp       démarrage, boucle, actions des touches
src/config.*       configuration JSON (LittleFS), profils
src/defaults.cpp   collection par défaut (un profil par personne)
src/net.*          WiFi, point d'accès, portail captif, mDNS
src/clock.*        NTP + DS3231
src/light.*        bandeau WS2812B
src/codec.*        codec audio détecté au démarrage : ES8388 ou AC101 (I2C interne)
src/ac101.*        pilote AC101 (exemple d'ESP32-audioI2S, GPL-3.0)
src/player.*       lecteur audio (ESP32-audioI2S, tâche dédiée)
src/podcasts.*     flux RSS des podcasts
src/alarm.*        réveils, aurore, snooze, crépuscule, sonnerie de secours
src/keys.*         touches (anti-rebond, appuis courts / longs)
src/web.*          serveur web et API
src/web_ui.h       page web embarquée
src/logbuf.*       tampon du journal (copie de la sortie série)
src/ota.*          mise à jour : téléchargement / envoi vers la carte SD
src/tlsmem.*       tampons HTTPS (mbedTLS) en PSRAM
updater/           programme de mise à jour (partition factory)
partitions.csv     table des partitions
site/              page de flash GitHub Pages
tools/build_site.sh  assemble le site (_site/) après pio run
test/native/       tests sur PC (make -C test/native)
```
