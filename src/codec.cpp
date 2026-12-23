#include "codec.h"

#include <Wire.h>

#include "ac101.h"
#include "pins.h"

namespace Codec {

// Adresse 0x10 (broche CE à la masse) ou 0x11 ; selon les séries de cartes, le codec est sur l'I2C
// interne (IO33/IO32) ou sur IO23/IO18, partagé avec notre I2C externe (Wire1).
static uint8_t addr = 0x10;
static TwoWire *bus = &Wire;
static bool found = false;
static Chip kind = Chip::None;
static AC101 ac(&Wire);
static uint8_t level = 90;

// Registres utilisés
enum : uint8_t {
  CONTROL1 = 0x00, CONTROL2 = 0x01, CHIPPOWER = 0x02, ADCPOWER = 0x03, DACPOWER = 0x04,
  MASTERMODE = 0x08,
  DACCONTROL1 = 0x17, DACCONTROL2 = 0x18, DACCONTROL3 = 0x19, DACCONTROL4 = 0x1a, DACCONTROL5 = 0x1b,
  DACCONTROL16 = 0x26, DACCONTROL17 = 0x27, DACCONTROL20 = 0x2a, DACCONTROL21 = 0x2b, DACCONTROL23 = 0x2d,
  DACCONTROL24 = 0x2e, DACCONTROL25 = 0x2f, DACCONTROL26 = 0x30, DACCONTROL27 = 0x31,
};

static bool wr(uint8_t reg, uint8_t val) {
  bus->beginTransmission(addr);
  bus->write(reg);
  bus->write(val);
  return bus->endTransmission() == 0;
}

bool begin() {
  Wire.begin(PIN_CODEC_SDA, PIN_CODEC_SCL, 400000);
  auto probe = [](TwoWire *w, uint8_t a) {
    w->beginTransmission(a);
    return w->endTransmission() == 0;
  };
  // Wire1 (IO23/IO18) est démarré avant nous dans setup().
  struct { TwoWire *w; uint8_t a; const char *name; } tries[] = {
      {&Wire, 0x10, "I2C interne IO33/IO32"}, {&Wire, 0x11, "I2C interne IO33/IO32"},
      {&Wire1, 0x10, "I2C IO23/IO18"}, {&Wire1, 0x11, "I2C IO23/IO18"}};
  // AC101 (autre série de l'ESP32-A1S) : adresse 0x1A sur l'I2C interne, broches I2S LRCK/DOUT inversées.
  if (probe(&Wire, 0x1A)) {
    kind = Chip::AC101;
    found = ac.begin();  // Wire déjà démarré
    if (found) {
      ac.SetVolumeHeadphone(63);
      setOutputLevel(level);
    }
    log_i("Codec AC101 (0x1a sur IO33/IO32) %s", found ? "initialisé" : "en erreur");
    return found;
  }
  bool seen = false;
  for (auto &t : tries) {
    if (probe(t.w, t.a)) {
      bus = t.w;
      addr = t.a;
      seen = true;
      log_i("ES8388 trouvé en 0x%02x sur %s", t.a, t.name);
      break;
    }
  }
  if (!seen) {
    // Inventaire des deux bus pour le diagnostic (autre codec, autres broches...).
    String a, b;
    for (uint8_t i = 0x08; i < 0x78; i++) {
      if (probe(&Wire, i)) a += String(" 0x") + String(i, HEX);
      if (probe(&Wire1, i)) b += String(" 0x") + String(i, HEX);
    }
    log_e("Aucun codec reconnu : pas de son. Bus IO33/IO32 :%s ; bus IO23/IO18 :%s", a.length() ? a.c_str() : " rien",
          b.length() ? b.c_str() : " rien");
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
  kind = Chip::ES8388;
  setOutputLevel(level);
  log_i("ES8388 %s", ok ? "initialisé" : "en erreur");
  return ok;
}

bool present() { return found; }
Chip chip() { return kind; }
const char *name() { return kind == Chip::AC101 ? "AC101" : kind == Chip::ES8388 ? "ES8388" : "aucun"; }
int lrckPin() { return kind == Chip::AC101 ? PIN_I2S_LRCK_AC101 : PIN_I2S_LRCK; }
int doutPin() { return kind == Chip::AC101 ? PIN_I2S_DOUT_AC101 : PIN_I2S_DOUT; }

static bool muted = false;

void setSampleRate(uint32_t hz) {
  static uint32_t current = 0;
  if (kind != Chip::AC101 || !found || hz == 0 || hz == current) return;
  static const struct { uint32_t hz; AC101::I2sSampleRate_t v; } rates[] = {
      {8000, AC101::SAMPLE_RATE_8000},   {11025, AC101::SAMPLE_RATE_11052}, {12000, AC101::SAMPLE_RATE_12000},
      {16000, AC101::SAMPLE_RATE_16000}, {22050, AC101::SAMPLE_RATE_22050}, {24000, AC101::SAMPLE_RATE_24000},
      {32000, AC101::SAMPLE_RATE_32000}, {44100, AC101::SAMPLE_RATE_44100}, {48000, AC101::SAMPLE_RATE_48000},
      {96000, AC101::SAMPLE_RATE_96000}};
  for (auto &r : rates)
    if (r.hz == hz) {
      ac.SetI2sSampleRate(r.v);
      current = hz;
      log_i("AC101 : %u Hz", (unsigned)hz);
      return;
    }
}

static void applyAc101() {
  // Haut-parleurs 0-31 (la lib attend 0-63) ; casque laissé au maximum, le volume se règle dans le décodeur.
  ac.SetVolumeSpeaker(muted ? 0 : (uint8_t)(63 * min<uint8_t>(level, 100) / 100));
  ac.SetVolumeHeadphone(muted ? 0 : (uint8_t)(63 * min<uint8_t>(level, 100) / 100));
}

void mute(bool m) {
  muted = m;
  if (!found) return;
  if (kind == Chip::AC101) applyAc101();
  else wr(DACCONTROL3, m ? 0x04 : 0x00);
}

void setOutputLevel(uint8_t pct) {
  level = pct;
  if (!found) return;
  if (kind == Chip::AC101) {
    applyAc101();
    return;
  }
  uint8_t v = (uint8_t)(0x21 * min<uint8_t>(pct, 100) / 100);  // 0x21 = +4,5 dB max, 0x1e = 0 dB
  if (v > 0x1e) v = 0x1e;
  wr(DACCONTROL24, v);
  wr(DACCONTROL25, v);
  wr(DACCONTROL26, v);
  wr(DACCONTROL27, v);
}

}  // namespace Codec
