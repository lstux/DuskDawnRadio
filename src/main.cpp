// Radio-réveil — AI-Thinker ESP32 Audio Kit v2.2
// Étape 1 : configuration, WiFi (point d'accès + portail captif), interface web,
// heure NTP + DS3231, lampe d'ambiance WS2812B, touches.

#include <Arduino.h>
#include <Wire.h>

#include "clock.h"
#include "config.h"
#include "keys.h"
#include "light.h"
#include "net.h"
#include "pins.h"
#include "version.h"
#include "web.h"

static void onKey(Keys::Id key, Keys::Event ev) {
  static const char *evName[] = {"court", "long", "très long"};
  log_i("%s : appui %s", Keys::name(key), evName[(int)ev]);

  switch (key) {
    case Keys::KEY1:
      // Appui très long (8 s) : on oublie le WiFi et on repasse en point d'accès.
      if (ev == Keys::Event::VeryLong) Net::forgetWifi();
      break;
    case Keys::KEY2:
      if (ev == Keys::Event::Short) Light::toggle();
      break;
    case Keys::KEY3:  // intensité -
      if (ev == Keys::Event::Short) Light::setLamp(true, Light::color(), max(8, Light::level() - 32));
      break;
    case Keys::KEY6:  // intensité +
      if (ev == Keys::Event::Short) Light::setLamp(true, Light::color(), min(255, Light::level() + 32));
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  log_i("Radio-réveil %s, PSRAM %s (%u octets)", FIRMWARE_VERSION, psramFound() ? "OK" : "absente", ESP.getPsramSize());

  // Ampli coupé tant que l'audio n'est pas en place (étape 2).
  pinMode(PIN_AMP_ENABLE, OUTPUT);
  digitalWrite(PIN_AMP_ENABLE, LOW);

  Config::begin();

  Wire1.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_EXT_FREQ);
  Clock::begin();

  Light::begin();
  Keys::begin(onKey);
  Net::begin();
  Web::begin();
}

void loop() {
  Net::loop();
  Clock::loop();
  Light::loop();
  Keys::loop();
  Web::loop();
  delay(2);
}
