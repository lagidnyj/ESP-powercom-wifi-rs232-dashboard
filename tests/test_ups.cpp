#include <assert.h>
#include <stdint.h>

#include <deque>
#include <iostream>
#include <vector>

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

#include "UpsJson.h"
#include "UpsPoller.h"
#include "WebInterface.h"

uint32_t fakeMillis = 0;
FakeWiFi WiFi;
FakeEsp ESP;
FakeMDNS MDNS;

class NoWifi : public WifiBackend {
 public:
  WifiLoadResult load(WifiCredentials &) override { return WifiLoadResult::Missing; }
  bool save(const WifiCredentials &) override { return false; }
  bool connect(const WifiCredentials &) override { return false; }
  bool connected() override { return false; }
  bool startAccessPoint() override { return false; }
  bool stopAccessPoint() override { return false; }
};

class FakeSerial : public Stream {
 public:
  int available() override { return static_cast<int>(incoming.size()); }
  int read() override {
    if (incoming.empty()) return -1;
    const uint8_t value = incoming.front();
    incoming.pop_front();
    return value;
  }
  size_t write(uint8_t value) override {
    if (failWrite) return 0;
    sent.push_back(value);
    return 1;
  }
  void receive(const uint8_t *bytes, size_t count) {
    for (size_t i = 0; i < count; ++i) incoming.push_back(bytes[i]);
  }

  std::deque<uint8_t> incoming;
  std::vector<uint8_t> sent;
  bool failWrite = false;
};

int main() {
  const uint8_t valid[UPS_FRAME_SIZE] =
      {42, 198, 135, 135, 96, 48, 97, 0, 0, 0x11, 2, 'K', 104, 0, 0, 0};
  FakeSerial serial;
  UpsPoller ups(serial);
  ESP8266WebServer server;
  NoWifi backend;
  WifiManager wifi(backend, "", "");
  MdnsService mdns;
  configureWebServer(server, ups, wifi, mdns);
  assert(server.request("/"));
  assert(server.statusCode == 200 && server.contentType == "text/html; charset=utf-8");
  assert(server.body.find("fetch('/api/ups'") != std::string::npos);
  assert(server.request("/api/ups"));
  assert(server.statusCode == 200 && server.contentType == "application/json");
  assert(server.headers["Cache-Control"] == "no-store");
  std::cout << server.body << '\n';

  serial.incoming.push_back(0x55);
  ups.update(100);
  assert(serial.incoming.empty());
  assert(serial.sent.size() == 1 && serial.sent[0] == 0x01);
  assert(ups.isPolling() && ups.lastFrame() == nullptr);
  serial.receive(valid, UPS_FRAME_SIZE);
  ups.update(599);
  assert(ups.isPolling() && ups.lastFrame() == nullptr);
  ups.update(600);
  assert(!ups.isPolling() && ups.status() == UpsPollStatus::Ok);
  assert(ups.lastFrame() && isUpsOnBattery(*ups.lastFrame()));
  fakeMillis = 650;
  assert(server.request("/api/ups"));
  std::cout << server.body << '\n';

  ups.update(1100);
  serial.receive(valid, 8);
  ups.update(1600);
  assert(ups.status() == UpsPollStatus::Timeout && ups.lastFrame()->bytes[0] == 42);
  fakeMillis = 1600;
  assert(server.request("/api/ups"));
  std::cout << server.body << '\n';

  ups.update(2100);
  serial.receive(valid, UPS_FRAME_SIZE);
  ups.update(2200);
  serial.incoming.push_back(0x99);
  ups.update(2600);
  assert(ups.status() == UpsPollStatus::InvalidFrame && ups.lastFrame()->bytes[0] == 42);

  for (size_t index : {size_t(7), size_t(8), size_t(11)}) {
    const uint32_t start = static_cast<uint32_t>(3100 + (index == 7 ? 0 : index == 8 ? 1000 : 2000));
    uint8_t invalid[UPS_FRAME_SIZE];
    for (size_t i = 0; i < UPS_FRAME_SIZE; ++i) invalid[i] = valid[i];
    invalid[index] ^= 0x01;
    ups.update(start);
    serial.receive(invalid, UPS_FRAME_SIZE);
    ups.update(start + 500);
    assert(ups.status() == UpsPollStatus::InvalidFrame && ups.lastFrame()->bytes[0] == 42);
  }

  ups.update(6100);
  ups.update(6600);
  assert(ups.status() == UpsPollStatus::Timeout && ups.lastFrame()->bytes[0] == 42);
  ups.update(7100);
  uint8_t recovered[UPS_FRAME_SIZE];
  for (size_t i = 0; i < UPS_FRAME_SIZE; ++i) recovered[i] = valid[i];
  recovered[0] = 7;
  recovered[9] = 0;
  serial.receive(recovered, UPS_FRAME_SIZE);
  ups.update(7600);
  assert(ups.status() == UpsPollStatus::Ok && ups.lastFrame()->bytes[0] == 7);
  assert(!isUpsOnBattery(*ups.lastFrame()));
  for (uint8_t command : serial.sent) assert(command == 0x01);

  FakeSerial failedSerial;
  UpsPoller failed(failedSerial);
  failedSerial.failWrite = true;
  failed.update(0);
  assert(failed.status() == UpsPollStatus::WriteError && !failed.isPolling());
  failedSerial.failWrite = false;
  failed.update(999);
  assert(failedSerial.sent.empty());
  failed.update(1000);
  assert(failed.isPolling() && failedSerial.sent.size() == 1);

  FakeSerial lateSerial;
  UpsPoller late(lateSerial);
  late.update(0);
  lateSerial.receive(valid, UPS_FRAME_SIZE);
  late.update(501);
  assert(late.status() == UpsPollStatus::Timeout && late.lastFrame() == nullptr);
  late.update(1000);
  assert(lateSerial.incoming.empty() && late.isPolling());
  lateSerial.receive(valid, UPS_FRAME_SIZE);
  late.update(1200);
  lateSerial.incoming.push_back(0x99);
  late.update(1501);
  assert(late.status() == UpsPollStatus::InvalidFrame && late.lastFrame() == nullptr);

  FakeSerial wrapSerial;
  UpsPoller wrap(wrapSerial);
  wrap.update(UINT32_MAX - 100);
  wrapSerial.receive(valid, UPS_FRAME_SIZE);
  wrap.update(398);
  assert(wrap.isPolling());
  wrap.update(399);
  assert(wrap.status() == UpsPollStatus::Ok && wrap.lastSuccessMs() == 399);
  wrap.update(898);
  assert(!wrap.isPolling());
  wrap.update(899);
  assert(wrap.isPolling() && wrapSerial.sent.size() == 2);
}
