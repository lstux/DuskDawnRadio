#include "keys.h"

#include "pins.h"

namespace Keys {

static const uint8_t PINS[COUNT] = {PIN_KEY1, PIN_KEY2, PIN_KEY3, PIN_KEY6};
static const char *NAMES[COUNT] = {"KEY1", "KEY2", "KEY3", "KEY6"};

static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_MS = 800;
static const uint32_t VERY_LONG_MS = 8000;

struct State {
  bool pressed = false;
  bool raw = false;
  uint32_t changedAt = 0;
  uint32_t pressedAt = 0;
  uint8_t fired = 0;  // 0 rien, 1 Long envoyé, 2 VeryLong envoyé
};

static State st[COUNT];
static Handler handler = nullptr;

void begin(Handler h) {
  handler = h;
  for (int i = 0; i < COUNT; i++) {
    // GPIO36 est une entrée seule sans pull-up interne : la carte a sa propre résistance.
    pinMode(PINS[i], PINS[i] >= 34 ? INPUT : INPUT_PULLUP);
  }
}

void loop() {
  uint32_t now = millis();
  for (int i = 0; i < COUNT; i++) {
    State &s = st[i];
    bool raw = digitalRead(PINS[i]) == LOW;
    if (raw != s.raw) {
      s.raw = raw;
      s.changedAt = now;
    }
    if (now - s.changedAt >= DEBOUNCE_MS && raw != s.pressed) {
      s.pressed = raw;
      if (raw) {
        s.pressedAt = now;
        s.fired = 0;
      } else if (s.fired == 0 && handler) {
        handler((Id)i, Event::Short);
      }
    }
    if (s.pressed && handler) {
      uint32_t held = now - s.pressedAt;
      if (s.fired == 0 && held >= LONG_MS) {
        s.fired = 1;
        handler((Id)i, Event::Long);
      } else if (s.fired == 1 && held >= VERY_LONG_MS) {
        s.fired = 2;
        handler((Id)i, Event::VeryLong);
      }
    }
  }
}

const char *name(Id key) { return NAMES[key]; }

}  // namespace Keys
