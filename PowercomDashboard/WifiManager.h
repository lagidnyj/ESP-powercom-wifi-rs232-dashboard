#pragma once

#include <stddef.h>
#include <stdint.h>

struct WifiCredentials {
  char ssid[33];
  char password[64];
};

bool makeWifiCredentials(WifiCredentials &out, const char *ssid, const char *password);

enum class WifiLoadResult { Loaded, Missing, Error };
enum class WifiState {
  TryingSketch,
  TryingSaved,
  SetupReady,
  TryingSetup,
  SetupConnected,
  SetupFailed,
  SaveFailed,
  ApStopFailed,
  ApStartFailed,
  Connected
};

class WifiBackend {
 public:
  virtual ~WifiBackend() = default;
  virtual WifiLoadResult load(WifiCredentials &credentials) = 0;
  virtual bool save(const WifiCredentials &credentials) = 0;
  virtual bool connect(const WifiCredentials &credentials) = 0;
  virtual bool connected() = 0;
  virtual bool startAccessPoint() = 0;
  virtual bool stopAccessPoint() = 0;
};

class WifiManager {
 public:
  WifiManager(WifiBackend &backend, const char *sketchSsid, const char *sketchPassword);
  void begin(uint32_t now);
  void update(uint32_t now);
  bool submit(const WifiCredentials &credentials, uint32_t now);

  WifiState state() const { return state_; }
  bool setupAvailable() const;
  bool storageError() const { return storageError_; }
  bool sketchError() const { return sketchError_; }

 private:
  void startPreferred(uint32_t now);
  void startSavedOrAccessPoint(uint32_t now);
  void startAccessPoint(uint32_t now);
  void attempt(const WifiCredentials &credentials, WifiState state, uint32_t now);

  WifiBackend &backend_;
  WifiCredentials sketch_ = {};
  WifiCredentials saved_ = {};
  WifiCredentials candidate_ = {};
  bool sketchAvailable_ = false;
  bool sketchError_ = false;
  bool savedAvailable_ = false;
  bool storageError_ = false;
  bool disconnected_ = false;
  uint32_t stateSince_ = 0;
  uint32_t disconnectedSince_ = 0;
  WifiState state_ = WifiState::ApStartFailed;
};

const char *wifiStateName(WifiState state);
