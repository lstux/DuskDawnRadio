#pragma once

// Allocation mémoire de mbedTLS (HTTPS) : les gros tampons vont en PSRAM.
// Sans cela, chaque connexion sécurisée demande ~40 Ko de RAM interne d'un seul tenant,
// que l'ESP32 n'a souvent plus une fois le WiFi, le serveur web et l'audio démarrés.
namespace TlsMem {
void begin();
}
