#pragma once
#include <Arduino.h>
#include <time.h>

namespace Clock {
void begin();             // à appeler après Wire1.begin()
void loop();
void applyTimezone();     // relit config.tz / config.ntpServer
bool rtcPresent();
bool ntpSynced();
bool timeValid();         // l'heure système est plausible (RTC, NTP ou réglage manuel)
void setUtc(time_t utc);  // réglage manuel (navigateur), met aussi la RTC à jour
float rtcTemperature();   // la DS3231 a un thermomètre intégré
String nowString();       // "2026-12-20 17:26:10"
}  // namespace Clock
