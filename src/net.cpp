#include "net.h"

#include <DNSServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "config.h"

namespace Net {

static Mode currentMode = Mode::Connecting;
static DNSServer dns;
static bool dnsRunning = false;
static String apName;
static uint32_t connectStart = 0;
static uint32_t lastRetry = 0;

static const uint32_t CONNECT_TIMEOUT_MS = 20000;
static const uint32_t RETRY_PERIOD_MS = 60000;  // en mode AP, on retente le WiFi enregistré
static uint32_t lastDnsCheck = 0;

// Les serveurs DNS de lwIP sont communs à toutes les interfaces : ouvrir puis fermer le point
// d'accès (ou changer de mode WiFi) peut effacer ceux reçus par DHCP. La résolution échoue alors
// partout (erreur 202 = EAI_FAIL, affichée « -54 »). On vérifie et on complète si besoin.
static void ensureDns() {
  IPAddress dns0 = WiFi.STA.dnsIP(0);
  IPAddress apIp = WiFi.softAPIP();
  bool bad0 = dns0 == IPAddress((uint32_t)0) || dns0 == IPAddress(192, 168, 4, 1) || (dnsRunning && dns0 == apIp);
  if (bad0) {
    IPAddress gw = WiFi.gatewayIP();
    IPAddress fix = gw != IPAddress((uint32_t)0) ? gw : IPAddress(1, 1, 1, 1);
    WiFi.STA.dnsIP(0, fix);
    log_w("DNS principal invalide (%s), remplacé par %s", dns0.toString().c_str(), fix.toString().c_str());
  }
  if (WiFi.STA.dnsIP(1) == IPAddress((uint32_t)0)) WiFi.STA.dnsIP(1, IPAddress(1, 1, 1, 1));  // secours
}

static void startAp() {
  if (dnsRunning) return;
  WiFi.mode(config.wifiSsid.length() ? WIFI_AP_STA : WIFI_AP);
  const char *pass = config.apPass.length() >= 8 ? config.apPass.c_str() : nullptr;
  WiFi.softAP(apName.c_str(), pass);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());  // portail captif : tout pointe vers nous
  dnsRunning = true;
  currentMode = Mode::AccessPoint;
  log_i("Point d'accès '%s' ouvert sur %s", apName.c_str(), WiFi.softAPIP().toString().c_str());
}

static void stopAp() {
  if (!dnsRunning) return;
  dns.stop();
  dnsRunning = false;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  log_i("Point d'accès fermé");
}

static void startStation() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(config.hostname.c_str());
  WiFi.begin(config.wifiSsid.c_str(), config.wifiPass.c_str());
  connectStart = millis();
  currentMode = Mode::Connecting;
  log_i("Connexion à '%s'...", config.wifiSsid.c_str());
}

void begin() {
  uint64_t mac = ESP.getEfuseMac();
  char buf[32];
  snprintf(buf, sizeof(buf), "RadioReveil-%04X", (uint16_t)(mac >> 32));
  apName = buf;

  WiFi.persistent(false);  // les identifiants vivent dans config.json
  WiFi.setAutoReconnect(true);
  if (config.wifiSsid.length()) {
    startStation();
  } else {
    startAp();
  }
}

void loop() {
  if (dnsRunning) dns.processNextRequest();

  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected && currentMode != Mode::Station) {
    currentMode = Mode::Station;
    stopAp();
    MDNS.end();
    if (MDNS.begin(config.hostname.c_str())) MDNS.addService("http", "tcp", 80);
    ensureDns();
    lastDnsCheck = millis();
    log_i("Connecté, IP %s, passerelle %s, DNS %s / %s, http://%s.local", WiFi.localIP().toString().c_str(),
          WiFi.gatewayIP().toString().c_str(), WiFi.STA.dnsIP(0).toString().c_str(), WiFi.STA.dnsIP(1).toString().c_str(),
          config.hostname.c_str());
    return;
  }

  if (connected && millis() - lastDnsCheck > 30000) {
    lastDnsCheck = millis();
    ensureDns();
  }

  if (currentMode == Mode::Connecting && millis() - connectStart > CONNECT_TIMEOUT_MS) {
    log_w("WiFi injoignable, ouverture du point d'accès");
    startAp();
    lastRetry = millis();
    return;
  }

  // Connexion perdue après avoir été établie : la reconnexion auto s'en charge,
  // mais si ça dure on ouvre le point d'accès pour pouvoir reconfigurer.
  if (currentMode == Mode::Station && !connected) {
    currentMode = Mode::Connecting;
    connectStart = millis();
    log_w("WiFi perdu, tentative de reconnexion");
  }

  if (currentMode == Mode::AccessPoint && config.wifiSsid.length() && millis() - lastRetry > RETRY_PERIOD_MS) {
    lastRetry = millis();
    // Ne pas couper le point d'accès si quelqu'un y est connecté pour configurer.
    if (WiFi.softAPgetStationNum() == 0) WiFi.begin(config.wifiSsid.c_str(), config.wifiPass.c_str());
  }
}

Mode mode() { return currentMode; }
bool apActive() { return dnsRunning; }
String apSsid() { return apName; }

String ip() {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  if (dnsRunning) return WiFi.softAPIP().toString();
  return "";
}

void forgetWifi() {
  config.wifiSsid = "";
  config.wifiPass = "";
  Config::save();
  delay(200);
  ESP.restart();
}

}  // namespace Net
