#include "EspWifiBackend.h"

#include <ESP8266WiFi.h>
#include <stdio.h>

#include "WiFiCredentials.h"
#include "WifiStorage.h"

void EspWifiBackend::begin() {
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(false, false);
}

WifiLoadResult EspWifiBackend::load(WifiCredentials &credentials) {
  return loadWifiCredentials(credentials);
}

bool EspWifiBackend::save(const WifiCredentials &credentials) {
  return saveWifiCredentials(credentials);
}

bool EspWifiBackend::connect(const WifiCredentials &credentials) {
  if (!WiFi.disconnect(false, false)) return false;
  if (!WiFi.enableSTA(true)) return false;
  WiFi.begin(credentials.ssid, credentials.password);
  return true;
}

bool EspWifiBackend::connected() {
  return WiFi.status() == WL_CONNECTED;
}

bool EspWifiBackend::startAccessPoint() {
  if (!WiFi.disconnect(false, false) || !WiFi.mode(WIFI_AP_STA)) return false;
  char ssid[24];
  snprintf(ssid, sizeof(ssid), "Powercom-Setup-%06X",
           static_cast<unsigned int>(ESP.getChipId()));
  if (WiFi.softAP(ssid, UPS_SETUP_AP_PASSWORD)) return true;
  WiFi.mode(WIFI_STA);
  return false;
}

bool EspWifiBackend::stopAccessPoint() {
  return WiFi.mode(WIFI_STA);
}
