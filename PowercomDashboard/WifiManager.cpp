#include "WifiManager.h"

#include <string.h>

#include "Settings.h"

bool makeWifiCredentials(WifiCredentials &out, const char *ssid, const char *password) {
  if (ssid == nullptr || password == nullptr) return false;
  const size_t ssidLength = strlen(ssid);
  const size_t passwordLength = strlen(password);
  if (ssidLength == 0 || ssidLength > 32 ||
      (passwordLength != 0 && (passwordLength < 8 || passwordLength > 63))) return false;
  memset(&out, 0, sizeof(out));
  memcpy(out.ssid, ssid, ssidLength);
  memcpy(out.password, password, passwordLength);
  return true;
}

WifiManager::WifiManager(WifiBackend &backend, const char *sketchSsid, const char *sketchPassword)
    : backend_(backend) {
  sketchAvailable_ = makeWifiCredentials(sketch_, sketchSsid, sketchPassword);
  sketchError_ = !sketchAvailable_ &&
                 ((sketchSsid != nullptr && sketchSsid[0] != '\0') ||
                  (sketchPassword != nullptr && sketchPassword[0] != '\0'));
}

void WifiManager::begin(uint32_t now) {
  const WifiLoadResult result = backend_.load(saved_);
  savedAvailable_ = result == WifiLoadResult::Loaded;
  storageError_ = result == WifiLoadResult::Error;
  startPreferred(now);
}

void WifiManager::startPreferred(uint32_t now) {
  if (sketchAvailable_) {
    attempt(sketch_, WifiState::TryingSketch, now);
  } else {
    startSavedOrAccessPoint(now);
  }
}

void WifiManager::startSavedOrAccessPoint(uint32_t now) {
  if (savedAvailable_) {
    attempt(saved_, WifiState::TryingSaved, now);
  } else {
    startAccessPoint(now);
  }
}

void WifiManager::startAccessPoint(uint32_t now) {
  stateSince_ = now;
  state_ = backend_.startAccessPoint() ? WifiState::SetupReady : WifiState::ApStartFailed;
}

void WifiManager::attempt(const WifiCredentials &credentials, WifiState state, uint32_t now) {
  stateSince_ = now;
  state_ = state;
  if (!backend_.connect(credentials)) {
    if (state == WifiState::TryingSketch) startSavedOrAccessPoint(now);
    else if (state == WifiState::TryingSaved) startAccessPoint(now);
    else state_ = WifiState::SetupFailed;
  }
}

void WifiManager::update(uint32_t now) {
  if (state_ == WifiState::TryingSketch || state_ == WifiState::TryingSaved ||
      state_ == WifiState::TryingSetup) {
    if (backend_.connected()) {
      if (state_ == WifiState::TryingSetup) {
        if (!backend_.save(candidate_)) {
          storageError_ = true;
          state_ = WifiState::SaveFailed;
          return;
        }
        saved_ = candidate_;
        savedAvailable_ = true;
        storageError_ = false;
        stateSince_ = now;
        state_ = WifiState::SetupConnected;
        return;
      }
      disconnected_ = false;
      state_ = WifiState::Connected;
    } else if (static_cast<uint32_t>(now - stateSince_) >= WIFI_CONNECT_TIMEOUT_MS) {
      if (state_ == WifiState::TryingSketch) startSavedOrAccessPoint(now);
      else if (state_ == WifiState::TryingSaved) startAccessPoint(now);
      else state_ = WifiState::SetupFailed;
    }
  } else if (state_ == WifiState::SetupConnected) {
    if (!backend_.connected()) {
      state_ = WifiState::SetupFailed;
    } else if (static_cast<uint32_t>(now - stateSince_) >= WIFI_AP_SUCCESS_GRACE_MS) {
      if (backend_.stopAccessPoint()) {
        disconnected_ = false;
        state_ = WifiState::Connected;
      } else {
        state_ = WifiState::ApStopFailed;
      }
    }
  } else if (state_ == WifiState::Connected) {
    if (backend_.connected()) {
      disconnected_ = false;
    } else if (!disconnected_) {
      disconnected_ = true;
      disconnectedSince_ = now;
    } else if (static_cast<uint32_t>(now - disconnectedSince_) >= WIFI_RECONNECT_GRACE_MS) {
      disconnected_ = false;
      startPreferred(now);
    }
  } else if (state_ == WifiState::ApStartFailed &&
             static_cast<uint32_t>(now - stateSince_) >= WIFI_AP_RETRY_MS) {
    startAccessPoint(now);
  }
}

bool WifiManager::setupAvailable() const {
  return state_ == WifiState::SetupReady || state_ == WifiState::TryingSetup ||
         state_ == WifiState::SetupConnected ||
         state_ == WifiState::SetupFailed || state_ == WifiState::SaveFailed ||
         state_ == WifiState::ApStopFailed;
}

bool WifiManager::submit(const WifiCredentials &credentials, uint32_t now) {
  if (!setupAvailable() || state_ == WifiState::TryingSetup ||
      state_ == WifiState::SetupConnected) return false;
  if (memchr(credentials.ssid, '\0', sizeof(credentials.ssid)) == nullptr ||
      memchr(credentials.password, '\0', sizeof(credentials.password)) == nullptr ||
      !makeWifiCredentials(candidate_, credentials.ssid, credentials.password)) return false;
  attempt(candidate_, WifiState::TryingSetup, now);
  return true;
}

const char *wifiStateName(WifiState state) {
  switch (state) {
    case WifiState::TryingSketch: return "trying_sketch";
    case WifiState::TryingSaved: return "trying_saved";
    case WifiState::SetupReady: return "setup_ready";
    case WifiState::TryingSetup: return "trying_setup";
    case WifiState::SetupConnected: return "setup_connected";
    case WifiState::SetupFailed: return "setup_failed";
    case WifiState::SaveFailed: return "save_failed";
    case WifiState::ApStopFailed: return "ap_stop_failed";
    case WifiState::ApStartFailed: return "ap_start_failed";
    case WifiState::Connected: return "connected";
  }
  return "unknown";
}
