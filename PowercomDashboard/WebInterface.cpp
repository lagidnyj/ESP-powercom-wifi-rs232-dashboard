#include "WebInterface.h"

#include <ESP8266WiFi.h>
#include <string.h>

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
  <p>Wi-Fi: <span id="wifi">завантаження</span></p>
  <p>Адреса: <a href="http://usp.local/">usp.local</a> (<span id="mdns">перевірка</span>)</p>
  <p>IP у домашній мережі: <code id="ip">—</code></p>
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
    async function refreshWifi() {
      try {
        const response = await fetch('/api/wifi', {cache: 'no-store'});
        if (!response.ok) throw new Error('HTTP ' + response.status);
        const result = await response.json();
        document.getElementById('wifi').textContent =
          result.status +
          (result.sketch_error ? ' (некоректні дані у скетчі)' : '') +
          (result.storage_error ? ' (помилка збережених даних)' : '');
        document.getElementById('ip').textContent = result.ip || 'немає підключення';
        const mdns = {
          offline: 'немає підключення', probing: 'перевірка назви',
          ready: 'працює', error: 'помилка, використовуйте IP',
          conflict: 'назва зайнята, використовуйте IP'
        };
        document.getElementById('mdns').textContent = mdns[result.mdns] || result.mdns;
      } catch (error) {
        document.getElementById('wifi').textContent = 'немає зв’язку з вебсервером';
      }
    }
    refresh();
    refreshWifi();
    setInterval(refresh, 2000);
    setInterval(refreshWifi, 2000);
  </script>
</body>
</html>
)HTML";

const char SETUP_PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="uk">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Налаштування Wi-Fi ДБЖ</title>
</head>
<body>
  <h1>Налаштування Wi-Fi</h1>
  <p>Підключіться до домашньої мережі 2,4 ГГц. Дані зберігаються лише після успіху.</p>
  <form id="setup">
    <p><label>Назва мережі <input name="ssid" required maxlength="32" autocomplete="off"></label></p>
    <p><label>Пароль <input name="password" type="password" maxlength="63" autocomplete="off"></label></p>
    <p>Для відкритої мережі залиште пароль порожнім.</p>
    <button type="submit">Підключити</button>
  </form>
  <p id="status">Завантаження...</p>
  <p id="network-address" hidden>IP у домашній мережі: <code id="ip"></code>.
    Після переходу до домашньої мережі відкрийте <a href="http://usp.local/">usp.local</a> або цю IP-адресу.
    <span id="mdns"></span>
  </p>
  <p>Після успіху точка доступу вимкнеться через 20 секунд. Якщо IP не з'явився, знайдіть його у списку DHCP роутера.</p>
  <p><a href="/api/ups">Поточні дані ДБЖ (JSON)</a></p>
  <script>
    const messages = {
      setup_ready: 'Очікування налаштувань.',
      trying_setup: 'Пробуємо підключитися...',
      setup_connected: 'Підключено, дані збережено. Запишіть IP перед вимкненням точки доступу.',
      setup_failed: 'Не вдалося підключитися. Перевірте дані та спробуйте ще раз.',
      save_failed: 'Підключено, але не вдалося зберегти дані. Спробуйте ще раз.',
      ap_stop_failed: 'Дані збережено, але не вдалося вимкнути точку доступу. Спробуйте ще раз.'
    };
    async function refresh() {
      try {
        const response = await fetch('/api/wifi', {cache: 'no-store'});
        if (!response.ok) throw new Error('HTTP ' + response.status);
        const result = await response.json();
        document.getElementById('status').textContent =
          (messages[result.status] || result.status) +
          (result.sketch_error ? ' Дані Wi-Fi у скетчі некоректні.' : '') +
          (result.storage_error && result.status !== 'save_failed'
            ? ' Збережені дані пошкоджені або недоступні.' : '');
        document.getElementById('network-address').hidden = !result.ip;
        if (result.ip) {
          document.getElementById('ip').textContent = result.ip;
          document.getElementById('mdns').textContent =
            result.mdns === 'conflict' ? 'Назва зайнята; використовуйте IP.' :
            result.mdns === 'error' ? 'mDNS недоступний; використовуйте IP.' : '';
        }
      } catch (error) {
        document.getElementById('status').textContent =
          'Зв’язок з точкою доступу втрачено. Підключіться до домашньої мережі; за потреби знайдіть IP на роутері.';
      }
    }
    document.getElementById('setup').addEventListener('submit', async (event) => {
      event.preventDefault();
      const form = event.target;
      try {
        const response = await fetch('/setup', {
          method: 'POST', headers: {'Content-Type': 'application/x-www-form-urlencoded'},
          body: new URLSearchParams(new FormData(form))
        });
        form.elements.password.value = '';
        if (!response.ok) {
          document.getElementById('status').textContent = response.status === 400
            ? 'Неправильні дані: назва до 32 байтів, пароль 8–63 байти або порожній.'
            : 'Зараз не можна почати підключення. Спробуйте ще раз.';
        } else {
          await refresh();
        }
      } catch (error) {
        document.getElementById('status').textContent = 'Не вдалося надіслати налаштування.';
      }
    });
    refresh();
    setInterval(refresh, 2000);
  </script>
</body>
</html>
)HTML";

bool isSetupRequest(ESP8266WebServer &server, const WifiManager &wifi) {
  return wifi.setupAvailable() && server.client().localIP() == WiFi.softAPIP();
}

void sendSetupStatus(ESP8266WebServer &server, const WifiManager &wifi, const MdnsService &mdns) {
  String json = "{\"status\":\"";
  json += wifiStateName(wifi.state());
  json += "\",\"storage_error\":";
  json += wifi.storageError() ? "true" : "false";
  json += ",\"sketch_error\":";
  json += wifi.sketchError() ? "true" : "false";
  json += ",\"ip\":";
  if (WiFi.status() == WL_CONNECTED) {
    json += "\"";
    json += WiFi.localIP().toString();
    json += "\"";
  } else {
    json += "null";
  }
  json += ",\"mdns\":\"";
  json += mdnsStateName(mdns.state());
  json += "\"}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}
}

void configureWebServer(ESP8266WebServer &server, UpsPoller &ups, WifiManager &wifi,
                        MdnsService &mdns) {
  server.on("/", HTTP_GET, [&server, &wifi]() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8",
                  isSetupRequest(server, wifi) ? SETUP_PAGE : PAGE);
  });
  server.on("/api/ups", HTTP_GET, [&server, &ups]() {
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", makeUpsJson(ups, millis()));
  });
  server.on("/setup", HTTP_GET, [&server, &wifi]() {
    if (!isSetupRequest(server, wifi)) {
      server.send(404, "text/plain", "Not found");
      return;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", SETUP_PAGE);
  });
  server.on("/api/wifi", HTTP_GET, [&server, &wifi, &mdns]() {
    sendSetupStatus(server, wifi, mdns);
  });
  server.on("/setup", HTTP_POST, [&server, &wifi]() {
    if (!isSetupRequest(server, wifi)) {
      server.send(404, "text/plain", "Not found");
      return;
    }
    const String ssid = server.arg("ssid");
    const String password = server.arg("password");
    WifiCredentials credentials = {};
    if (!server.hasArg("ssid") || !server.hasArg("password") ||
        strlen(ssid.c_str()) != ssid.length() || strlen(password.c_str()) != password.length() ||
        !makeWifiCredentials(credentials, ssid.c_str(), password.c_str())) {
      server.send(400, "text/plain", "Invalid Wi-Fi credentials");
    } else if (!wifi.submit(credentials, millis())) {
      server.send(409, "text/plain", "Connection attempt already in progress");
    } else {
      server.sendHeader("Cache-Control", "no-store");
      server.send(202, "application/json", "{\"status\":\"trying_setup\"}");
    }
  });
}
