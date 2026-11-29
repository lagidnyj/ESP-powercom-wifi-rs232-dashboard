#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <string>

class IPAddress {
 public:
  IPAddress() : value_("0.0.0.0") {}
  explicit IPAddress(const char *value) : value_(value) {}
  bool operator!=(const IPAddress &other) const { return value_ != other.value_; }
  String toString() const { return String(value_.c_str()); }

 private:
  std::string value_;
};

enum WiFiMode { WIFI_STA = 1, WIFI_AP_STA = 3 };
enum wl_status_t { WL_IDLE_STATUS, WL_CONNECT_FAILED, WL_CONNECTED, WL_DISCONNECTED };

struct FakeWiFi {
  void persistent(bool value) { persistence = value; }
  bool setAutoReconnect(bool value) { autoReconnect = value; return true; }
  bool mode(WiFiMode value) { currentMode = value; return modeResult; }
  WiFiMode getMode() const { return currentMode; }
  bool enableSTA(bool) { return staResult; }
  bool disconnect(bool, bool erase) {
    erased = erase;
    state = WL_DISCONNECTED;
    return disconnectResult;
  }
  wl_status_t begin(const char *ssid, const char *password) {
    lastSsid = ssid;
    lastPassword = password;
    return connectResult;
  }
  wl_status_t status() { return state; }
  IPAddress localIP() const { return stationIP; }
  bool softAP(const char *ssid, const char *password) {
    apSsid = ssid;
    apPassword = password;
    return apResult;
  }
  int softAPIP() const { return 1; }

  bool persistence = true;
  bool autoReconnect = true;
  bool erased = true;
  bool modeResult = true;
  bool disconnectResult = true;
  bool staResult = true;
  bool apResult = true;
  WiFiMode currentMode = WIFI_STA;
  IPAddress stationIP;
  wl_status_t state = WL_DISCONNECTED;
  wl_status_t connectResult = WL_IDLE_STATUS;
  std::string lastSsid, lastPassword, apSsid, apPassword;
};

struct FakeEsp {
  uint32_t getChipId() const { return 0x123456; }
};

extern FakeWiFi WiFi;
extern FakeEsp ESP;
