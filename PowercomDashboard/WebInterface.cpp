#include "WebInterface.h"

#include "UpsJson.h"

namespace {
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
  <p>Останнє опитування: <span id="status">завантаження</span></p>
  <p>Робота від батареї: <span id="battery">—</span></p>
  <p>Вік останнього коректного кадру: <span id="age">—</span></p>
  <p>Сирі дані (не відкалібровані):</p>
  <pre id="raw">—</pre>
  <p><a href="/api/ups">JSON</a></p>
  <script>
    const statuses = {
      not_polled: 'ще не завершено', ok: 'успішно', timeout: 'тайм-аут або неповний кадр',
      invalid_frame: 'некоректний кадр', write_error: 'помилка передачі'
    };
    async function refresh() {
      try {
        const response = await fetch('/api/ups', {cache: 'no-store'});
        if (!response.ok) throw new Error('HTTP ' + response.status);
        const result = await response.json();
        document.getElementById('status').textContent =
          (statuses[result.status] || result.status) + (result.polling ? ' (опитування...)' : '');
        document.getElementById('battery').textContent =
          result.data ? (result.data.on_battery ? 'так' : 'ні') : '—';
        document.getElementById('age').textContent =
          result.data ? result.data.age_ms + ' мс' : '—';
        document.getElementById('raw').textContent =
          result.data ? JSON.stringify(result.data.raw, null, 2) : '—';
      } catch (error) {
        document.getElementById('status').textContent = 'немає зв’язку з вебсервером';
      }
    }
    refresh();
    setInterval(refresh, 2000);
  </script>
</body>
</html>
)HTML";
}

void configureWebServer(ESP8266WebServer &server, UpsPoller &ups) {
  server.on("/", [&server]() {
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  server.on("/api/ups", [&server, &ups]() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", makeUpsJson(ups, millis()));
  });
}
