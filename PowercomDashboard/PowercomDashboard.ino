#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include "Settings.h"
#include "EspWifiBackend.h"
#include "MdnsService.h"
#include "UpsPoller.h"
#include "WebInterface.h"
#include "WiFiCredentials.h"

ESP8266WebServer server(80);
UpsPoller ups(Serial);
EspWifiBackend wifiBackend;
WifiManager wifi(wifiBackend, UPS_WIFI_SSID, UPS_WIFI_PASSWORD);
MdnsService mdns;

void setup() {
  digitalWrite(UPS_DTR_PIN, LOW);
  pinMode(UPS_DTR_PIN, OUTPUT);
  Serial.begin(UPS_UART_BAUD, SERIAL_8N1);

  wifiBackend.begin();
  wifi.begin(millis());
  configureWebServer(server, ups, wifi, mdns);
  server.begin();
}

void loop() {
  ups.update(millis());
  wifi.update(millis());
  mdns.update(millis());
  server.handleClient();
}
