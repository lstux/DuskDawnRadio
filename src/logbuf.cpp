#include "logbuf.h"

#include <esp_log.h>
#include <hal/uart_ll.h>
#include <rom/ets_sys.h>

#include <cstdarg>

namespace LogBuf {

// En RAM interne : ets_printf peut être appelé pendant une écriture en flash (cache coupé).
static const uint32_t SIZE = 16384;  // puissance de 2
static DRAM_ATTR char ring[SIZE];
static volatile uint32_t total = 0;  // nombre d'octets écrits depuis le démarrage
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static vprintf_like_t idfVprintf = nullptr;

static inline void IRAM_ATTR push(char c) {
  portENTER_CRITICAL_SAFE(&mux);
  ring[total & (SIZE - 1)] = c;
  total = total + 1;
  portEXIT_CRITICAL_SAFE(&mux);
}

// Remplace la sortie de ets_printf (log_x d'Arduino) : UART0 + tampon.
static void IRAM_ATTR putcHook(char c) {
  while (uart_ll_get_txfifo_len(&UART0) == 0) {
  }
  uart_ll_write_txfifo(&UART0, (const uint8_t *)&c, 1);
  push(c);
}

// Sortie des journaux ESP-IDF (WiFi, lwIP...) : sortie d'origine + tampon.
static int vprintfHook(const char *fmt, va_list args) {
  char buf[256];
  va_list copy;
  va_copy(copy, args);
  int n = vsnprintf(buf, sizeof(buf), fmt, copy);
  va_end(copy);
  for (int i = 0; i < n && i < (int)sizeof(buf) - 1; i++) push(buf[i]);
  return idfVprintf ? idfVprintf(fmt, args) : n;
}

void begin() {
  ets_install_putc1(putcHook);
  idfVprintf = esp_log_set_vprintf(vprintfHook);
}

uint32_t position() { return total; }

uint32_t read(uint32_t since, String &out, bool &truncated, size_t max) {
  uint32_t end = total;
  truncated = false;
  if (since > end) since = 0;  // la carte a redémarré : on repart du début
  if (end - since > SIZE - 64) {
    since = end - (SIZE - 64);  // marge : des octets arrivent pendant la copie
    truncated = true;
  }
  if (end - since > max) end = since + max;
  out.reserve(end - since);
  for (uint32_t i = since; i < end; i++) out += ring[i & (SIZE - 1)];
  return end;
}

const char *resetReason() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "mise sous tension";
    case ESP_RST_EXT: return "bouton RST";
    case ESP_RST_SW: return "redémarrage logiciel";
    case ESP_RST_PANIC: return "plantage (exception)";
    case ESP_RST_INT_WDT: return "chien de garde (interruptions)";
    case ESP_RST_TASK_WDT: return "chien de garde (tâche bloquée)";
    case ESP_RST_WDT: return "chien de garde";
    case ESP_RST_DEEPSLEEP: return "sortie de veille";
    case ESP_RST_BROWNOUT: return "baisse de tension (alimentation trop faible)";
    case ESP_RST_SDIO: return "SDIO";
    default: return "inconnue";
  }
}

}  // namespace LogBuf
