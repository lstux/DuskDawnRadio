#pragma once
// Brochage de l'AI-Thinker ESP32 Audio Kit v2.2 (module ESP32-A1S, codec ES8388).
// Tout le câblage est ici : modifie ce fichier si tu changes de branchement.

// --- I2C externe (2e contrôleur, Wire1) : OLED SSD1306 + RTC DS3231 ---
// Connecteur du haut. Ne pas appuyer sur KEY4/KEY5 : elles mettent ces lignes à la masse.
#define PIN_I2C_SDA 23
#define PIN_I2C_SCL 18
#define I2C_EXT_FREQ 400000

// --- I2C interne du codec ES8388 (1er contrôleur, Wire), dans le module ---
#define PIN_CODEC_SDA 33
#define PIN_CODEC_SCL 32

// --- I2S vers le codec ES8388 ---
#define PIN_I2S_MCLK 0   // partagé avec le bouton BOOT
#define PIN_I2S_BCLK 27
#define PIN_I2S_LRCK 25
#define PIN_I2S_DOUT 26
#define PIN_I2S_DIN 35
// Série à codec AC101 (adresse I2C 0x1A) : LRCK et DOUT sont inversés.
#define PIN_I2S_LRCK_AC101 26
#define PIN_I2S_DOUT_AC101 25

// --- Sorties ---
#define PIN_LEDS 22        // WS2812B (la LED D4 de la carte clignote avec)
#define PIN_AMP_ENABLE 21  // ampli des haut-parleurs, actif à l'état haut

// --- Entrées ---
#define PIN_HEADPHONE_DETECT 39  // entrée seule

// Touches, actives à l'état bas. KEY4 (IO23) et KEY5 (IO18) servent à l'I2C.
#define PIN_KEY1 36  // entrée seule, pull-up sur la carte
#define PIN_KEY2 13  // nécessite DIP switch 1 sur ON (et 3 sur ON pour la SD)
#define PIN_KEY3 19
#define PIN_KEY6 5

// --- Carte SD en mode 1 bit (DIP 1 et 3 sur ON, 2/4/5 sur OFF) ---
#define SD_MMC_ONE_BIT true

// --- LEDs ---
#define LEDS_MAX 300  // nombre maximum ; le nombre réel se règle dans l'interface web
