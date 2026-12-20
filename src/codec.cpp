#include "codec.h"

#include <Wire.h>

#include "pins.h"

namespace Codec {

static const uint8_t ADDR = 0x10;
static bool found = false;

// Registres utilisés
enum : uint8_t {
  CONTROL1 = 0x00, CONTROL2 = 0x01, CHIPPOWER = 0x02, ADCPOWER = 0x03, DACPOWER = 0x04,
  MASTERMODE = 0x08,
  DACCONTROL1 = 0x17, DACCONTROL2 = 0x18, DACCONTROL3 = 0x19, DACCONTROL4 = 0x1a, DACCONTROL5 = 0x1b,
  DACCONTROL16 = 0x26, DACCONTROL17 = 0x27, DACCONTROL20 = 0x2a, DACCONTROL21 = 0x2b, DACCONTROL23 = 0x2d,
  DACCONTROL24 = 0x2e, DACCONTROL25 = 0x2f, DACCONTROL26 = 0x30, DACCONTROL27 = 0x31,
};

static bool wr(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool begin() {
  Wire.begin(PIN_CODEC_SDA, PIN_CODEC_SCL, 400000);
  Wire.beginTransmission(ADDR);
  if (Wire.endTransmission() != 0) {
    log_e("ES8388 absent sur l'I2C interne");
    return false;
  }
  bool ok = true;
  ok &= wr(DACCONTROL3, 0x04);   // DAC muet pendant la configuration
  ok &= wr(CONTROL2, 0x50);
  ok &= wr(CHIPPOWER, 0x00);     // tout alimenté
  ok &= wr(MASTERMODE, 0x00);    // esclave I2S (l'ESP32 fournit les horloges)
  ok &= wr(DACPOWER, 0x3e);
  ok &= wr(CONTROL1, 0x12);
  ok &= wr(DACCONTROL1, 0x18);   // I2S 16 bits
  ok &= wr(DACCONTROL2, 0x02);   // MCLK/Fs = 256
  ok &= wr(DACCONTROL16, 0x1B);
  ok &= wr(DACCONTROL17, 0x90);  // DAC gauche vers mixeur gauche
  ok &= wr(DACCONTROL20, 0x90);  // DAC droit vers mixeur droit
  ok &= wr(DACCONTROL21, 0x80);
  ok &= wr(DACCONTROL23, 0x00);
  ok &= wr(DACCONTROL4, 0x00);   // volume numérique 0 dB
  ok &= wr(DACCONTROL5, 0x00);
  ok &= wr(ADCPOWER, 0xff);      // ADC (micro) coupé : inutile ici
  ok &= wr(DACPOWER, 0x3c);      // LOUT1/ROUT1 + LOUT2/ROUT2 actives
  ok &= wr(DACCONTROL3, 0x00);   // DAC actif
  found = ok;
  setOutputLevel(90);
  log_i("ES8388 %s", ok ? "initialisé" : "en erreur");
  return ok;
}

bool present() { return found; }

void mute(bool m) {
  if (found) wr(DACCONTROL3, m ? 0x04 : 0x00);
}

void setOutputLevel(uint8_t pct) {
  if (!found) return;
  uint8_t v = (uint8_t)(0x21 * min<uint8_t>(pct, 100) / 100);  // 0x21 = +4,5 dB max, 0x1e = 0 dB
  if (v > 0x1e) v = 0x1e;
  wr(DACCONTROL24, v);
  wr(DACCONTROL25, v);
  wr(DACCONTROL26, v);
  wr(DACCONTROL27, v);
}

}  // namespace Codec
