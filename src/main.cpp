// Radio-réveil — AI-Thinker ESP32 Audio Kit v2.2
// Configuration, WiFi (point d'accès + portail captif), interface web,
// heure NTP + DS3231, lampe d'ambiance WS2812B, webradios et podcasts, touches.

#include <Arduino.h>
#include <Wire.h>

#include "clock.h"
#include "config.h"
#include "keys.h"
#include "light.h"
#include "net.h"
#include "pins.h"
#include "player.h"
#include "version.h"
#include "web.h"

static void onKey(Keys::Id key, Keys::Event ev) {
  static const char *evName[] = {"court", "long", "très long"};
  log_i("%s : appui %s", Keys::name(key), evName[(int)ev]);

  switch (key) {
    case Keys::KEY1:  // lampe ; 8 s : oublie le WiFi et repasse en point d'accès
      if (ev == Keys::Event::Short) Light::toggle();
      else if (ev == Keys::Event::VeryLong) Net::forgetWifi();
      break;
    case Keys::KEY2:  // lecture / arrêt de la radio ; appui long : pause
      if (ev == Keys::Event::Short) Player::togglePlay();
      else if (ev == Keys::Event::Long) Player::togglePause();
      break;
    case Keys::KEY3:  // volume - ; appui long : station précédente
      if (ev == Keys::Event::Short) Player::volumeStep(-5);
      else if (ev == Keys::Event::Long) Player::prevStation();
      break;
    case Keys::KEY6:  // volume + ; appui long : station suivante
      if (ev == Keys::Event::Short) Player::volumeStep(5);
      else if (ev == Keys::Event::Long) Player::nextStation();
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  log_i("Radio-réveil %s, PSRAM %s (%u octets)", FIRMWARE_VERSION, psramFound() ? "OK" : "absente", ESP.getPsramSize());

  Config::begin();

  Wire1.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_EXT_FREQ);
  Clock::begin();

  Light::begin();
  Player::begin();
  Keys::begin(onKey);
  Net::begin();
  Web::begin();
}

void loop() {
  Net::loop();
  Clock::loop();
  Light::loop();
  Player::loop();
  Keys::loop();
  Web::loop();
  delay(2);
}
