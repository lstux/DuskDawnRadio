#pragma once
#include <Arduino.h>

namespace Net {
enum class Mode { Connecting, Station, AccessPoint };

void begin();
void loop();
Mode mode();
bool apActive();       // le point d'accès de configuration est ouvert
String apSsid();
String ip();
void forgetWifi();     // efface le WiFi enregistré et redémarre en point d'accès
}  // namespace Net
