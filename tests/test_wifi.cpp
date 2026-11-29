#include <assert.h>
#include <string.h>

#include <string>
#include <vector>
#include <iostream>

#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

#include "EspWifiBackend.h"
#include "Settings.h"
#include "UpsPoller.h"
#include "WebInterface.h"
#include "WifiStorage.h"

uint32_t fakeMillis = 0;
FakeWiFi WiFi;
FakeEsp ESP;
FakeEEPROM EEPROM;
FakeMDNS MDNS;

class FakeBackend : public WifiBackend {
 public:
  WifiLoadResult load(WifiCredentials &out) override {
    if (loadResult == WifiLoadResult::Loaded) out = stored;
    return loadResult;
  }
  bool save(const WifiCredentials &value) override {
    ++saves;
    if (!saveResult) return false;
    stored = value;
    loadResult = WifiLoadResult::Loaded;
    return true;
  }
  bool connect(const WifiCredentials &value) override {
    attempts.emplace_back(value.ssid);
    up = false;
    return connectResult;
  }
  bool connected() override { return up; }
  bool startAccessPoint() override { ++apStarts; return apStartResult; }
  bool stopAccessPoint() override { ++apStops; return apStopResult; }

  WifiLoadResult loadResult = WifiLoadResult::Missing;
  WifiCredentials stored = {};
  bool saveResult = true;
  bool connectResult = true;
  bool apStartResult = true;
  bool apStopResult = true;
  bool up = false;
  int saves = 0, apStarts = 0, apStops = 0;
  std::vector<std::string> attempts;
};

class SilentSerial : public Stream {
 public:
  int available() override { return 0; }
  int read() override { return -1; }
  size_t write(uint8_t value) override {
    assert(value == 0x01);
    ++polls;
    return 1;
  }
  int polls = 0;
};

int main() {
  WifiCredentials credentials = {};
  assert(!makeWifiCredentials(credentials, "", "12345678"));
  assert(!makeWifiCredentials(credentials, "wifi", "1234567"));
  assert(!makeWifiCredentials(credentials, std::string(33, 's').c_str(), ""));
  assert(!makeWifiCredentials(credentials, "wifi", std::string(64, 'p').c_str()));
  assert(makeWifiCredentials(credentials, std::string(32, 's').c_str(), std::string(63, 'p').c_str()));
  assert(makeWifiCredentials(credentials, "open network", ""));

  EEPROM.clear();
  assert(loadWifiCredentials(credentials) == WifiLoadResult::Missing);
  assert(makeWifiCredentials(credentials, "saved", "password1"));
  assert(saveWifiCredentials(credentials));
  WifiCredentials loaded = {};
  assert(loadWifiCredentials(loaded) == WifiLoadResult::Loaded);
  assert(strcmp(loaded.ssid, "saved") == 0 && strcmp(loaded.password, "password1") == 0);
  EEPROM.commitResult = false;
  assert(makeWifiCredentials(credentials, "new", "password2"));
  assert(!saveWifiCredentials(credentials));
  assert(loadWifiCredentials(loaded) == WifiLoadResult::Loaded && strcmp(loaded.ssid, "saved") == 0);
  EEPROM.storage[8] ^= 0x01;
  assert(loadWifiCredentials(loaded) == WifiLoadResult::Error);

  FakeBackend priority;
  priority.loadResult = WifiLoadResult::Loaded;
  assert(makeWifiCredentials(priority.stored, "saved", "password1"));
  WifiManager manager(priority, "sketch", "password2");
  manager.begin(0);
  assert(manager.state() == WifiState::TryingSketch && priority.attempts[0] == "sketch");
  manager.update(WIFI_CONNECT_TIMEOUT_MS - 1);
  assert(priority.attempts.size() == 1);
  manager.update(WIFI_CONNECT_TIMEOUT_MS);
  assert(manager.state() == WifiState::TryingSaved && priority.attempts[1] == "saved");
  priority.up = true;
  manager.update(WIFI_CONNECT_TIMEOUT_MS + 1);
  assert(manager.state() == WifiState::Connected && priority.saves == 0 && priority.apStarts == 0);
  priority.up = false;
  manager.update(20000);
  manager.update(20000 + WIFI_RECONNECT_GRACE_MS - 1);
  assert(manager.state() == WifiState::Connected);
  manager.update(20000 + WIFI_RECONNECT_GRACE_MS);
  assert(manager.state() == WifiState::TryingSketch && priority.attempts.back() == "sketch");

  FakeBackend sketchSuccess;
  sketchSuccess.loadResult = WifiLoadResult::Loaded;
  assert(makeWifiCredentials(sketchSuccess.stored, "saved", "password1"));
  WifiManager preferred(sketchSuccess, "sketch", "password2");
  preferred.begin(0);
  sketchSuccess.up = true;
  preferred.update(1);
  assert(preferred.state() == WifiState::Connected && sketchSuccess.saves == 0);
  assert(strcmp(sketchSuccess.stored.ssid, "saved") == 0);

  FakeBackend noSketch;
  noSketch.loadResult = WifiLoadResult::Loaded;
  assert(makeWifiCredentials(noSketch.stored, "saved", "password1"));
  WifiManager savedOnly(noSketch, "", "");
  savedOnly.begin(0);
  assert(savedOnly.state() == WifiState::TryingSaved && noSketch.attempts[0] == "saved");

  FakeBackend bothFail;
  bothFail.loadResult = WifiLoadResult::Loaded;
  assert(makeWifiCredentials(bothFail.stored, "previous", "password1"));
  WifiManager fallback(bothFail, "preferred", "password2");
  fallback.begin(0);
  fallback.update(WIFI_CONNECT_TIMEOUT_MS);
  fallback.update(2 * WIFI_CONNECT_TIMEOUT_MS);
  assert(fallback.state() == WifiState::SetupReady && bothFail.apStarts == 1);
  assert(makeWifiCredentials(credentials, "candidate", "password3"));
  assert(fallback.submit(credentials, 2 * WIFI_CONNECT_TIMEOUT_MS));
  fallback.update(3 * WIFI_CONNECT_TIMEOUT_MS);
  assert(fallback.state() == WifiState::SetupFailed && bothFail.saves == 0);
  assert(strcmp(bothFail.stored.ssid, "previous") == 0);
  WifiManager reboot(bothFail, "", "");
  reboot.begin(0);
  assert(reboot.state() == WifiState::TryingSaved && bothFail.attempts.back() == "previous");

  FakeBackend invalidSketch;
  WifiManager invalid(invalidSketch, "name", "short");
  invalid.begin(0);
  assert(invalid.sketchError() && invalid.state() == WifiState::SetupReady);

  FakeBackend setup;
  setup.loadResult = WifiLoadResult::Error;
  WifiManager provision(setup, "", "");
  SilentSerial serial;
  UpsPoller ups(serial);
  ESP8266WebServer server;
  MdnsService mdns;
  provision.begin(0);
  configureWebServer(server, ups, provision, mdns);
  assert(provision.state() == WifiState::SetupReady && provision.storageError());
  assert(server.request("/") && server.body.find("Налаштування Wi-Fi") != std::string::npos);
  assert(server.request("/api/wifi") && server.body.find("\"storage_error\":true") != std::string::npos);
  assert(server.body.find("\"ip\":null") != std::string::npos);
  server.client().local = 2;
  assert(server.request("/") && server.body.find("Останнє опитування") != std::string::npos);
  assert(server.request("/setup", HTTP_POST, {{"ssid", "evil"}, {"password", "password1"}}));
  assert(server.statusCode == 404 && setup.attempts.empty());
  assert(server.request("/setup") && server.statusCode == 404);
  server.client().local = 1;
  assert(server.request("/setup", HTTP_POST, {{"ssid", ""}, {"password", "password1"}}));
  assert(server.statusCode == 400 && setup.attempts.empty());
  assert(server.request("/setup", HTTP_POST, {{"ssid", "home"}, {"password", "password1"}}));
  assert(server.statusCode == 202 && provision.state() == WifiState::TryingSetup);
  assert(server.request("/api/wifi") && server.body.find("password1") == std::string::npos);
  assert(server.request("/setup", HTTP_POST, {{"ssid", "other"}, {"password", "password2"}}));
  assert(server.statusCode == 409);

  for (uint32_t now = 0; now <= WIFI_CONNECT_TIMEOUT_MS; now += 100) {
    ups.update(now);
    provision.update(now);
  }
  assert(serial.polls >= 15);
  assert(provision.state() == WifiState::SetupFailed && setup.saves == 0);
  fakeMillis = 20000;
  assert(server.request("/setup", HTTP_POST, {{"ssid", "home"}, {"password", "password1"}}));
  setup.up = true;
  setup.saveResult = false;
  provision.update(20001);
  assert(provision.state() == WifiState::SaveFailed && setup.saves == 1 && setup.apStops == 0);
  assert(server.request("/api/wifi") && server.body.find("save_failed") != std::string::npos);
  setup.saveResult = true;
  fakeMillis = 21000;
  assert(server.request("/setup", HTTP_POST, {{"ssid", "home"}, {"password", "password1"}}));
  setup.up = true;
  provision.update(21001);
  assert(provision.state() == WifiState::SetupConnected && setup.saves == 2 && setup.apStops == 0);
  assert(strcmp(setup.stored.ssid, "home") == 0 && !provision.storageError());
  WiFi.state = WL_CONNECTED;
  WiFi.stationIP = IPAddress("192.168.1.45");
  WiFi.currentMode = WIFI_AP_STA;
  mdns.update(21001);
  MDNS.probeResult(true);
  assert(server.request("/api/wifi"));
  std::cout << server.body << '\n';
  MDNS.probeResult(false);
  assert(server.request("/api/wifi") && server.body.find("\"mdns\":\"conflict\"") != std::string::npos);
  MDNS.probeResult(true);
  assert(server.request("/setup") && server.statusCode == 200);
  assert(server.request("/setup", HTTP_POST, {{"ssid", "home"}, {"password", "password1"}}));
  assert(server.statusCode == 409);
  const int pollsBeforeGrace = serial.polls;
  for (uint32_t now = 21001; now < 21001 + WIFI_AP_SUCCESS_GRACE_MS; now += 100) {
    ups.update(now);
    provision.update(now);
  }
  assert(serial.polls >= pollsBeforeGrace + 19);
  assert(provision.state() == WifiState::SetupConnected && setup.apStops == 0);
  provision.update(21001 + WIFI_AP_SUCCESS_GRACE_MS);
  assert(provision.state() == WifiState::Connected && setup.apStops == 1);
  assert(server.request("/setup") && server.statusCode == 404);
  WiFi.state = WL_DISCONNECTED;
  mdns.update(41002);
  assert(server.request("/api/wifi") && server.body.find("\"ip\":null") != std::string::npos);
  assert(server.body.find("\"mdns\":\"offline\"") != std::string::npos);

  FakeBackend apRetry;
  apRetry.apStartResult = false;
  WifiManager retry(apRetry, "", "");
  retry.begin(UINT32_MAX - 100);
  assert(retry.state() == WifiState::ApStartFailed);
  apRetry.apStartResult = true;
  retry.update(WIFI_AP_RETRY_MS - 102);
  assert(apRetry.apStarts == 1);
  retry.update(WIFI_AP_RETRY_MS - 101);
  assert(retry.state() == WifiState::SetupReady && apRetry.apStarts == 2);

  FakeBackend apStop;
  WifiManager stopFail(apStop, "", "");
  stopFail.begin(0);
  assert(makeWifiCredentials(credentials, "home", "password1"));
  assert(stopFail.submit(credentials, 1));
  apStop.up = true;
  apStop.apStopResult = false;
  stopFail.update(2);
  assert(stopFail.state() == WifiState::SetupConnected);
  stopFail.update(2 + WIFI_AP_SUCCESS_GRACE_MS);
  assert(stopFail.state() == WifiState::ApStopFailed && stopFail.setupAvailable());
  apStop.apStopResult = true;
  assert(stopFail.submit(credentials, 3 + WIFI_AP_SUCCESS_GRACE_MS));
  apStop.up = true;
  stopFail.update(4 + WIFI_AP_SUCCESS_GRACE_MS);
  stopFail.update(4 + 2 * WIFI_AP_SUCCESS_GRACE_MS);
  assert(stopFail.state() == WifiState::Connected);

  FakeBackend lostDuringGrace;
  WifiManager graceLost(lostDuringGrace, "", "");
  graceLost.begin(0);
  assert(graceLost.submit(credentials, 1));
  lostDuringGrace.up = true;
  graceLost.update(2);
  lostDuringGrace.up = false;
  graceLost.update(3);
  assert(graceLost.state() == WifiState::SetupFailed && graceLost.setupAvailable());
  assert(lostDuringGrace.saves == 1 && lostDuringGrace.apStops == 0);

  FakeBackend graceWrapBackend;
  WifiManager graceWrap(graceWrapBackend, "", "");
  const uint32_t graceStart = UINT32_MAX - 1000;
  graceWrap.begin(graceStart);
  assert(graceWrap.submit(credentials, graceStart));
  graceWrapBackend.up = true;
  graceWrap.update(graceStart);
  graceWrap.update(static_cast<uint32_t>(graceStart + WIFI_AP_SUCCESS_GRACE_MS - 1));
  assert(graceWrap.state() == WifiState::SetupConnected);
  graceWrap.update(static_cast<uint32_t>(graceStart + WIFI_AP_SUCCESS_GRACE_MS));
  assert(graceWrap.state() == WifiState::Connected);

  WiFi = FakeWiFi();
  MDNS = FakeMDNS();
  MdnsService dns;
  dns.update(0);
  assert(dns.state() == MdnsState::Offline && MDNS.begins == 0);
  WiFi.state = WL_CONNECTED;
  WiFi.stationIP = IPAddress("10.0.0.10");
  dns.update(1);
  assert(dns.state() == MdnsState::Probing && MDNS.begins == 1);
  assert(MDNS.name == "usp" && MDNS.serviceName == "http" && MDNS.protocolName == "tcp");
  assert(MDNS.servicePort == 80);
  MDNS.probeResult(true);
  dns.update(2);
  assert(dns.state() == MdnsState::Ready && MDNS.updates == 2);
  WiFi.state = WL_DISCONNECTED;
  dns.update(3);
  assert(dns.state() == MdnsState::Offline && MDNS.closes == 1);
  WiFi.state = WL_CONNECTED;
  dns.update(4);
  assert(dns.state() == MdnsState::Probing && MDNS.begins == 2);
  WiFi.stationIP = IPAddress("10.0.0.11");
  dns.update(5);
  assert(MDNS.closes == 2 && MDNS.begins == 3 && MDNS.address.toString().length() == 9);
  WiFi.currentMode = WIFI_AP_STA;
  dns.update(6);
  assert(MDNS.closes == 3 && MDNS.begins == 4);
  MDNS.probeResult(false);
  assert(dns.state() == MdnsState::Conflict);
  dns.update(7);
  assert(MDNS.closes == 4 && MDNS.begins == 4);
  dns.update(7 + MDNS_RETRY_MS - 1);
  assert(MDNS.begins == 4);
  dns.update(7 + MDNS_RETRY_MS);
  assert(dns.state() == MdnsState::Probing && MDNS.begins == 5);
  WiFi.state = WL_DISCONNECTED;
  dns.update(6000);
  WiFi.state = WL_CONNECTED;
  MDNS.beginResult = false;
  dns.update(UINT32_MAX - 100);
  assert(dns.state() == MdnsState::Error);
  MDNS.beginResult = true;
  dns.update(MDNS_RETRY_MS - 102);
  assert(dns.state() == MdnsState::Error);
  dns.update(MDNS_RETRY_MS - 101);
  assert(dns.state() == MdnsState::Probing);
  WiFi.state = WL_DISCONNECTED;
  dns.update(6000);
  WiFi.state = WL_CONNECTED;
  MDNS.serviceResult = false;
  const int closesBeforeFailure = MDNS.closes;
  dns.update(6001);
  assert(dns.state() == MdnsState::Error && MDNS.closes == closesBeforeFailure + 1);
  MDNS.serviceResult = true;
  MDNS.updateResult = false;
  dns.update(6001 + MDNS_RETRY_MS);
  assert(dns.state() == MdnsState::Error);
  MDNS.updateResult = true;
  MDNS.callbackResult = false;
  dns.update(6001 + 2 * MDNS_RETRY_MS);
  assert(dns.state() == MdnsState::Error);

  EEPROM.clear();
  EspWifiBackend esp;
  esp.begin();
  assert(!WiFi.persistence && !WiFi.autoReconnect && !WiFi.erased);
  assert(esp.startAccessPoint());
  assert(WiFi.apSsid == "Powercom-Setup-123456");
  assert(WiFi.apPassword == "host-test-not-a-secret" && WiFi.currentMode == WIFI_AP_STA);
  assert(esp.connect(credentials) && WiFi.lastSsid == "home" && !WiFi.erased);
  WiFi.connectResult = WL_CONNECT_FAILED;
  assert(esp.connect(credentials));
  assert(esp.stopAccessPoint() && WiFi.currentMode == WIFI_STA);
  WiFi.apResult = false;
  assert(!esp.startAccessPoint() && WiFi.currentMode == WIFI_STA);
  WiFi.apResult = true;
  assert(makeWifiCredentials(credentials, "persistent", "password1"));
  assert(esp.save(credentials));
  WifiManager espReboot(esp, "", "");
  espReboot.begin(0);
  assert(espReboot.state() == WifiState::TryingSaved && WiFi.lastSsid == "persistent");
}
