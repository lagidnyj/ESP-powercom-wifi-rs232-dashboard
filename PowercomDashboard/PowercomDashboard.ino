#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#include "Settings.h"
#include "UpsPoller.h"
#include "WebInterface.h"
#include "WiFiCredentials.h"

ESP8266WebServer server(80);
UpsPoller ups(Serial);

void setup() {
  digitalWrite(UPS_DTR_PIN, LOW);
  pinMode(UPS_DTR_PIN, OUTPUT);
  Serial.begin(UPS_UART_BAUD, SERIAL_8N1);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (UPS_WIFI_SSID[0] != '\0') {
    WiFi.begin(UPS_WIFI_SSID, UPS_WIFI_PASSWORD);
  }

  configureWebServer(server, ups);
  server.begin();
}

void loop() {
  ups.update(millis());
  server.handleClient();
}
