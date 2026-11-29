#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char *WIFI_SSID = "";
const char *WIFI_PASSWORD = "";

// Set these to match the UPS protocol; an empty command disables polling.
const unsigned long UART_BAUD = 9600;
const char POLL_COMMAND[] = "";
const unsigned long POLL_INTERVAL_MS = 5000;
const unsigned long RESPONSE_TIMEOUT_MS = 1000;
const unsigned long RESPONSE_IDLE_MS = 100;
const size_t MAX_RESPONSE_BYTES = 128;

ESP8266WebServer server(80);
String responseHex;
const char *pollStatus = "not configured";
bool awaitingResponse = false;
bool responseTruncated = false;
size_t responseBytes = 0;
unsigned long lastPollMs = 0;
unsigned long lastByteMs = 0;

const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="uk">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ДБЖ — ESP8266</title>
</head>
<body>
  <h1>ДБЖ</h1>
  <p>Стан опитування: <span id="status">завантаження</span></p>
  <p>Відповідь (HEX): <code id="response">—</code></p>
  <p id="truncated"></p>
  <script>
    async function refresh() {
      try {
        const response = await fetch('/api/ups', {cache: 'no-store'});
        if (!response.ok) throw new Error('HTTP ' + response.status);
        const data = await response.json();
        document.getElementById('status').textContent = data.status;
        document.getElementById('response').textContent = data.response || '—';
        document.getElementById('truncated').textContent =
          data.truncated ? 'Відповідь обрізано.' : '';
      } catch (error) {
        document.getElementById('status').textContent = 'немає зв’язку';
      }
    }
    refresh();
    setInterval(refresh, 2000);
  </script>
</body>
</html>
)HTML";

void handleUps() {
  String json = "{\"status\":\"";
  json += pollStatus;
  json += "\",\"response\":\"";
  json += responseHex;
  json += "\",\"truncated\":";
  json += responseTruncated ? "true}" : "false}";
  server.send(200, "application/json", json);
}

void pollUps() {
  if (sizeof(POLL_COMMAND) <= 1) {
    return;
  }

  unsigned long now = millis();
  if (!awaitingResponse && now - lastPollMs >= POLL_INTERVAL_MS) {
    while (Serial.available()) {
      Serial.read();
    }
    responseHex = "";
    responseBytes = 0;
    responseTruncated = false;
    pollStatus = "waiting";
    awaitingResponse = true;
    lastPollMs = now;
    Serial.write(reinterpret_cast<const uint8_t *>(POLL_COMMAND), sizeof(POLL_COMMAND) - 1);
  }

  if (!awaitingResponse) {
    return;
  }

  while (Serial.available()) {
    uint8_t value = Serial.read();
    if (responseBytes < MAX_RESPONSE_BYTES) {
      const char hex[] = "0123456789ABCDEF";
      if (responseBytes > 0) responseHex += ' ';
      responseHex += hex[value >> 4];
      responseHex += hex[value & 0x0F];
      responseBytes++;
    } else {
      responseTruncated = true;
    }
    lastByteMs = millis();
  }

  now = millis();
  if ((responseBytes > 0 && now - lastByteMs >= RESPONSE_IDLE_MS) ||
      now - lastPollMs >= RESPONSE_TIMEOUT_MS) {
    awaitingResponse = false;
    pollStatus = responseBytes > 0 ? "received" : "timeout";
  }
}

void setup() {
  Serial.begin(UART_BAUD);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (WIFI_SSID[0] != '\0') {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }

  server.on("/", []() {
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  server.on("/api/ups", handleUps);
  server.begin();
}

void loop() {
  server.handleClient();
  pollUps();
}
