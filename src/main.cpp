// Radio-réveil — AI-Thinker ESP32 Audio Kit v2.2
// Configuration, WiFi (point d'accès + portail captif), interface web,
// heure NTP + DS3231, lampe d'ambiance WS2812B, webradios et podcasts,
// réveil avec aurore, crépuscule, touches.

#include <Arduino.h>
#include <Wire.h>
#include <esp_heap_caps.h>

#include "alarm.h"
#include "clock.h"
#include "config.h"
#include "keys.h"
#include "light.h"
#include "logbuf.h"
#include "tlsmem.h"
#include "net.h"
#include "pins.h"
#include "player.h"
#include "version.h"
#include "web.h"

static void onKey(Keys::Id key, Keys::Event ev) {
  static const char *evName[] = {"court", "long", "très long"};
  log_i("%s : appui %s", Keys::name(key), evName[(int)ev]);

  // Pendant un réveil : KEY2 arrête, les autres touches font snooze.
  if (Alarm::busy() && Alarm::onKey(key == Keys::KEY2)) return;

  switch (key) {
    case Keys::KEY1:  // lampe ; long : crépuscule ; 8 s : oublie le WiFi et repasse en point d'accès
      if (ev == Keys::Event::Short) Light::toggle();
      else if (ev == Keys::Event::Long) Alarm::sunsetActive() ? Alarm::cancelSunset() : Alarm::startSunset(0);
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
  LogBuf::begin();
  TlsMem::begin();  // avant toute connexion HTTPS
  delay(200);
  log_i("DuskDawnRadio %s, démarrage (%s), flash %u Mo, PSRAM %s (%u octets)", FIRMWARE_VERSION, LogBuf::resetReason(),
        ESP.getFlashChipSize() >> 20, psramFound() ? "OK" : "absente", ESP.getPsramSize());

  Config::begin();

  Wire1.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_EXT_FREQ);
  Clock::begin();

  Light::begin();
  Player::begin();
  Alarm::begin();
  Keys::begin(onKey);
  Net::begin();
  Web::begin();
}

void loop() {
  Net::loop();
  Clock::loop();
  Light::loop();
  Player::loop();
  Alarm::loop();
  Keys::loop();
  Web::loop();
  // RAM interne basse (« failed to create mutex », échecs TLS...) : on le note dans le journal.
  static uint32_t lastHeapCheck = 0;
  if (millis() - lastHeapCheck > 10000) {
    lastHeapCheck = millis();
    size_t freeInt = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    if (freeInt < 30000)
      log_w("RAM interne basse : %u octets libres, plus gros bloc %u, minimum %u", (unsigned)freeInt,
            (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
            (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
  }
  delay(2);
}
