#pragma once

#include <ESP8266WiFi.h>

enum class MdnsState { Offline, Probing, Ready, Error, Conflict };

class MdnsService {
 public:
  void update(uint32_t now);
  MdnsState state() const { return state_; }

 private:
  IPAddress address_;
  uint32_t lastAttemptMs_ = 0;
  int mode_ = 0;
  bool started_ = false;
  bool attempted_ = false;
  MdnsState state_ = MdnsState::Offline;
};

const char *mdnsStateName(MdnsState state);
