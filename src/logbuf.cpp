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

// Sortie série asynchrone : une tâche de faible priorité vide le tampon vers l'UART.
// Avant, chaque caractère attendait la place dans la FIFO de l'UART (≈ 9 ms par ligne à 115200 bauds) :
// une rafale de messages (décodeur audio...) bloquait la tâche appelante et affamait le reste.
static volatile bool drainOn = false;
static uint32_t uartPos = 0;  // prochain octet du tampon à envoyer sur l'UART

static void drainTask(void *) {
  for (;;) {
    uint32_t end = total;
    if (end - uartPos > SIZE) uartPos = end - SIZE;  // trop de retard : on perd le plus ancien
    bool sent = false;
    while (uartPos != end && uart_ll_get_txfifo_len(&UART0) > 0) {
      char c = ring[uartPos & (SIZE - 1)];
      uart_ll_write_txfifo(&UART0, (const uint8_t *)&c, 1);
      uartPos++;
      sent = true;
    }
    vTaskDelay(sent && uartPos != end ? 1 : 5);
  }
}

// Remplace la sortie de ets_printf (log_x d'Arduino) : tampon, et UART directement tant que la
// tâche de sortie ne tourne pas (démarrage).
static void IRAM_ATTR putcHook(char c) {
  push(c);
  if (drainOn) return;
  while (uart_ll_get_txfifo_len(&UART0) == 0) {
  }
  uart_ll_write_txfifo(&UART0, (const uint8_t *)&c, 1);
  uartPos = total;
}

// Sortie des journaux ESP-IDF (WiFi, lwIP...) : tampon (+ sortie d'origine avant la tâche).
static int vprintfHook(const char *fmt, va_list args) {
  char buf[256];
  va_list copy;
  va_copy(copy, args);
  int n = vsnprintf(buf, sizeof(buf), fmt, copy);
  va_end(copy);
  for (int i = 0; i < n && i < (int)sizeof(buf) - 1; i++) push(buf[i]);
  if (drainOn) return n;
  int r = idfVprintf ? idfVprintf(fmt, args) : n;
  uartPos = total;
  return r;
}

void begin() {
  ets_install_putc1(putcHook);
  idfVprintf = esp_log_set_vprintf(vprintfHook);
  uartPos = total;
  if (xTaskCreatePinnedToCore(drainTask, "logout", 2048, nullptr, 1, nullptr, 0) == pdPASS) drainOn = true;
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
