#include "tlsmem.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform.h>

namespace TlsMem {

// En dessous de ce seuil (entiers des calculs RSA/ECC, petites structures), la RAM interne
// reste plus rapide ; au-dessus (tampons d'enregistrement de 16 Ko, certificats), PSRAM.
static const size_t PSRAM_THRESHOLD = 512;

static void *tlsCalloc(size_t n, size_t size) {
  size_t total = n * size;
  if (size && total / size != n) return nullptr;  // débordement
  void *p = nullptr;
  if (total >= PSRAM_THRESHOLD) p = heap_caps_calloc(1, total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(1, total, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p) p = heap_caps_calloc(1, total, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p;
}

static void tlsFree(void *p) { heap_caps_free(p); }

void begin() {
  if (!psramFound()) return;
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
  log_i("TLS : gros tampons en PSRAM");
}

}  // namespace TlsMem
