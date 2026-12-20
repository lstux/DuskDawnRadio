#include "clock.h"

#include <RTClib.h>
#include <Wire.h>
#include <esp_sntp.h>
#include <sys/time.h>

#include "config.h"

namespace Clock {

static RTC_DS3231 rtc;
static bool hasRtc = false;
static volatile bool syncPending = false;
static bool synced = false;

// Appelé par la pile SNTP (autre tâche) : on note juste l'événement.
static void onNtpSync(struct timeval *) { syncPending = true; }

static void setSystemTime(time_t utc) {
  struct timeval tv = {.tv_sec = utc, .tv_usec = 0};
  settimeofday(&tv, nullptr);
}

void applyTimezone() {
  // configTzTime règle TZ et (re)lance le client SNTP ; il réessaie tout seul sans réseau.
  configTzTime(config.tz.c_str(), config.ntpServer.c_str(), "time.google.com");
}

void begin() {
  sntp_set_time_sync_notification_cb(onNtpSync);

  hasRtc = rtc.begin(&Wire1);
  if (!hasRtc) {
    log_w("DS3231 absente sur l'I2C externe");
  } else if (rtc.lostPower()) {
    log_w("DS3231 présente mais heure perdue (pile ?), attente du NTP");
  } else {
    // La RTC garde l'heure UTC.
    setSystemTime(rtc.now().unixtime());
    log_i("Heure reprise de la DS3231");
  }
  applyTimezone();
}

void loop() {
  if (syncPending) {
    syncPending = false;
    synced = true;
    if (hasRtc) rtc.adjust(DateTime((uint32_t)time(nullptr)));
    log_i("Heure synchronisée par NTP : %s", nowString().c_str());
  }
}

bool rtcPresent() { return hasRtc; }
bool ntpSynced() { return synced; }
bool timeValid() { return time(nullptr) > 1700000000; }  // après novembre 2023

void setUtc(time_t utc) {
  setSystemTime(utc);
  if (hasRtc) rtc.adjust(DateTime((uint32_t)utc));
  log_i("Heure réglée manuellement : %s", nowString().c_str());
}

float rtcTemperature() { return hasRtc ? rtc.getTemperature() : NAN; }

String nowString() {
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  char buf[24];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &lt);
  return buf;
}

}  // namespace Clock
