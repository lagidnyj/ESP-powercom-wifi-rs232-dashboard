#include "MdnsService.h"

#include <ESP8266mDNS.h>

#include "Settings.h"

void MdnsService::update(uint32_t now) {
  if (WiFi.status() != WL_CONNECTED) {
    if (started_) MDNS.close();
    started_ = false;
    attempted_ = false;
    state_ = MdnsState::Offline;
    return;
  }

  const IPAddress currentAddress = WiFi.localIP();
  const int currentMode = static_cast<int>(WiFi.getMode());
  if (started_ && (currentAddress != address_ || currentMode != mode_)) {
    MDNS.close();
    started_ = false;
    attempted_ = false;
  } else if (started_ && state_ == MdnsState::Conflict) {
    MDNS.close();
    started_ = false;
    attempted_ = true;
    lastAttemptMs_ = now;
  }

  if (!started_) {
    if (attempted_ && static_cast<uint32_t>(now - lastAttemptMs_) < MDNS_RETRY_MS) return;
    attempted_ = true;
    lastAttemptMs_ = now;
    address_ = currentAddress;
    mode_ = currentMode;
    if (!MDNS.begin("usp", address_)) {
      state_ = MdnsState::Error;
      return;
    }
    started_ = true;
    state_ = MdnsState::Probing;
    if (!MDNS.setHostProbeResultCallback([this](const char *, bool success) {
          state_ = success ? MdnsState::Ready : MdnsState::Conflict;
        }) || !MDNS.addService("http", "tcp", 80)) {
      MDNS.close();
      started_ = false;
      state_ = MdnsState::Error;
      return;
    }
  }
  if (!MDNS.update() && state_ != MdnsState::Conflict) {
    MDNS.close();
    started_ = false;
    state_ = MdnsState::Error;
  }
}

const char *mdnsStateName(MdnsState state) {
  switch (state) {
    case MdnsState::Offline: return "offline";
    case MdnsState::Probing: return "probing";
    case MdnsState::Ready: return "ready";
    case MdnsState::Error: return "error";
    case MdnsState::Conflict: return "conflict";
  }
  return "unknown";
}
