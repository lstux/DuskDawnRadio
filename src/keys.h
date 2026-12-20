#pragma once
#include <Arduino.h>

namespace Keys {
enum Id : uint8_t { KEY1, KEY2, KEY3, KEY6, COUNT };
enum class Event : uint8_t { Short, Long, VeryLong };  // < 0,8 s, >= 0,8 s, >= 8 s

using Handler = void (*)(Id key, Event ev);

void begin(Handler h);
void loop();
const char *name(Id key);
}  // namespace Keys
