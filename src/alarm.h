#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

// Réveil avec aurore virtuelle, snooze, et crépuscule (extinction progressive de la lampe et du son).
namespace Alarm {

enum class State : uint8_t { Idle, Sunrise, Ringing, Snoozed };

void begin();  // après Config, Light et Player
void loop();

void stop();                    // arrête le réveil en cours (la lampe reste allumée)
void snooze();
bool busy();                    // aurore, sonnerie ou snooze en cours
void test(uint16_t sunriseSec, int profile, int alarmIndex);  // essai : aurore accélérée puis sonnerie
void startSunset(uint8_t minutes);  // 0 = durée par défaut
void cancelSunset();
bool sunsetActive();

// Appui sur une touche : renvoie true si le réveil l'a consommée (snooze / arrêt).
bool onKey(bool isStopKey);

void statusJson(JsonObject obj);
}  // namespace Alarm
