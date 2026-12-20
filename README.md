# DuskDawnRadio

**Page d'installation : https://lstux.github.io/DuskDawnRadio/** (flash depuis Chrome ou Edge, sans rien installer)

Firmware de radio-réveil pour la carte **AI-Thinker ESP32 Audio Kit v2.2** (module ESP32-A1S, codec ES8388, 8 Mo de PSRAM) :
webradios, podcasts, enceinte Bluetooth, réveil avec aurore et crépuscule sur LEDs WS2812B, écran OLED SSD1306 et RTC DS3231.

## État d'avancement

| Étape | Contenu | État |
|---|---|---|
| 1 | Configuration, WiFi (point d'accès + portail captif), interface web, heure NTP + DS3231, lampe LEDs, touches | **fait (v0.1.0)** |
| 2 | Webradios et mode Bluetooth | à faire |
| 3 | Réveil, aurore et crépuscule | à faire |
| 4 | Podcasts (flux RSS) | à faire |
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
pio run -t upload        # compile et flashe
pio device monitor       # journal série à 115200 bauds
```

La plateforme utilisée est *pioarduino* (cœur Arduino ESP32 3.3), téléchargée automatiquement au premier build.
L'interface web est intégrée au firmware : pas besoin de flasher de système de fichiers séparé.

Si le flash échoue, maintiens BOOT, appuie sur RST, puis relâche BOOT.

## Premier démarrage

1. Sans WiFi configuré, la carte ouvre le point d'accès **RadioReveil-XXXX**, mot de passe **radioreveil**.
2. Connecte ton téléphone : la page de configuration s'ouvre toute seule (sinon, va sur http://192.168.4.1).
3. Onglet **WiFi** : recherche ton réseau, saisis le mot de passe, la carte redémarre et s'y connecte.
4. L'interface est ensuite sur **http://radio-reveil.local** (ou l'IP donnée par ta box / le journal série).

Si le WiFi enregistré est injoignable pendant 20 s, le point d'accès se rouvre, et la carte retente le WiFi toutes les minutes tant que personne n'y est connecté.

## Touches (étape 1)

| Touche | Appui court | Appui très long (8 s) |
|---|---|---|
| KEY1 | — | oublie le WiFi et rouvre le point d'accès |
| KEY2 | allume / éteint la lampe | |
| KEY3 | lampe moins forte | |
| KEY6 | lampe plus forte | |

Les touches seront réaffectées aux étapes suivantes (mode, lecture/pause, snooze, volume).

## Heure

- Au démarrage, l'heure est reprise de la DS3231 (stockée en UTC).
- Dès que le WiFi est là, le NTP la corrige et remet la DS3231 à l'heure.
- Sans Internet (point d'accès), le bouton « Régler l'heure depuis ce téléphone » de l'onglet État fait le travail.

## API HTTP

| Méthode | URL | Rôle |
|---|---|---|
| GET | `/api/status` | heure, WiFi, RTC, lampe, mémoire |
| GET / POST | `/api/config` | lit / modifie la configuration (JSON partiel accepté) |
| GET | `/api/wifi/scan` | réseaux visibles (rappeler tant que `scanning` est vrai) |
| POST | `/api/wifi` | `{"ssid": "...", "pass": "..."}` puis redémarrage |
| POST | `/api/wifi/forget` | efface le WiFi |
| POST | `/api/light` | `{"on": true, "color": "#ff9329", "level": 160}` |
| POST | `/api/time` | `{"epoch": 1766247970}` (UTC) |
| POST | `/api/reboot` | redémarre |

La configuration est stockée dans `/config.json` sur LittleFS.

## Organisation du code

```
include/pins.h     brochage
include/version.h  version du firmware
src/main.cpp       démarrage, boucle, actions des touches
src/config.*       configuration JSON (LittleFS)
src/net.*          WiFi, point d'accès, portail captif, mDNS
src/clock.*        NTP + DS3231
src/light.*        bandeau WS2812B
src/keys.*         touches (anti-rebond, appuis courts / longs)
src/web.*          serveur web et API
src/web_ui.h       page web embarquée
site/              page de flash GitHub Pages
tools/build_site.sh  assemble le site (_site/) après pio run
```
