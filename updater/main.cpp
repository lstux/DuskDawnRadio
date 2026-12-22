// DuskDawnRadio — programme de mise à jour (partition « updater », 448 ko).
// Le firmware principal télécharge (ou reçoit) la nouvelle version dans /update.bin sur la carte SD,
// écrit /update.md5, puis redémarre ici. Ce programme vérifie le fichier, l'installe dans la
// partition « app » et redémarre sur le nouveau firmware. Sans fichier valide, il repart sur « app ».
// Si l'installation est interrompue (coupure de courant), le démarrage revient ici et recommence.
#include <Arduino.h>
#include <FS.h>
#include <MD5Builder.h>
#include <SD_MMC.h>
#include <Update.h>
#include <esp_ota_ops.h>

static const char *UPDATE_BIN = "/update.bin";
static const char *UPDATE_MD5 = "/update.md5";

static void bootApp(const char *why) {
  Serial.printf("[updater] %s : retour au firmware principal\n", why);
  const esp_partition_t *app = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0, nullptr);
  if (app) esp_ota_set_boot_partition(app);
  delay(100);
  ESP.restart();
}

static String fileMd5(File &f) {
  MD5Builder md5;
  md5.begin();
  md5.addStream(f, f.size());
  md5.calculate();
  f.seek(0);
  return md5.toString();
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n[updater] DuskDawnRadio, programme de mise à jour");

  if (!SD_MMC.begin("/sdcard", true)) {  // mode 1 bit (DIP 1 et 3 sur ON)
    bootApp("carte SD absente");
    return;
  }
  if (!SD_MMC.exists(UPDATE_BIN)) {
    bootApp("pas de /update.bin");
    return;
  }
  File f = SD_MMC.open(UPDATE_BIN, FILE_READ);
  size_t size = f.size();
  String expected;
  if (File m = SD_MMC.open(UPDATE_MD5, FILE_READ)) {
    expected = m.readString();
    expected.trim();
    m.close();
  }
  Serial.printf("[updater] %s : %u octets, md5 attendu %s\n", UPDATE_BIN, (unsigned)size, expected.c_str());
  if (size < 100000 || f.peek() != 0xE9) {  // 0xE9 : en-tête d'une image ESP32
    f.close();
    SD_MMC.remove(UPDATE_BIN);
    bootApp("fichier invalide (supprimé)");
    return;
  }
  String actual = fileMd5(f);
  if (expected.length() && !expected.equalsIgnoreCase(actual)) {
    f.close();
    SD_MMC.remove(UPDATE_BIN);
    bootApp(("md5 différent (" + actual + "), fichier supprimé").c_str());
    return;
  }

  // À partir d'ici la partition « app » est effacée : en cas d'échec on reste ici et on réessaie.
  if (!Update.begin(size, U_FLASH)) {
    Serial.printf("[updater] Update.begin : %s\n", Update.errorString());
    delay(3000);
    ESP.restart();
  }
  Update.setMD5(actual.c_str());
  uint8_t buf[4096];
  size_t done = 0;
  int lastPct = -1;
  while (done < size) {
    size_t n = f.read(buf, sizeof(buf));
    if (n == 0 || Update.write(buf, n) != n) break;
    done += n;
    int pct = done * 100 / size;
    if (pct / 10 != lastPct / 10) Serial.printf("[updater] %d %%\n", pct);
    lastPct = pct;
  }
  f.close();
  if (done != size || !Update.end(true)) {  // end() choisit « app » au prochain démarrage
    Serial.printf("[updater] échec : %s, nouvel essai\n", Update.errorString());
    delay(3000);
    ESP.restart();
  }
  SD_MMC.remove(UPDATE_BIN);
  SD_MMC.remove(UPDATE_MD5);
  Serial.println("[updater] mise à jour installée, redémarrage");
  delay(200);
  ESP.restart();
}

void loop() {}
