#pragma once

#include <Arduino.h>

#include "UpsProtocol.h"

enum class UpsPollStatus {
  NotPolled,
  Ok,
  Timeout,
  InvalidFrame,
  WriteError
};

class UpsPoller {
 public:
  explicit UpsPoller(Stream &serial);
  void update(uint32_t now);

  bool isPolling() const { return awaitingResponse_; }
  UpsPollStatus status() const { return status_; }
  const UpsFrame *lastFrame() const { return hasFrame_ ? &lastFrame_ : nullptr; }
  uint32_t lastSuccessMs() const { return lastSuccessMs_; }

 private:
  Stream &serial_;
  UpsFrame candidate_ = {};
  UpsFrame lastFrame_ = {};
  size_t receivedBytes_ = 0;
  uint32_t lastPollMs_ = 0;
  uint32_t lastSuccessMs_ = 0;
  bool pollStarted_ = false;
  bool awaitingResponse_ = false;
  bool overflow_ = false;
  bool hasFrame_ = false;
  UpsPollStatus status_ = UpsPollStatus::NotPolled;
};

const char *upsPollStatusName(UpsPollStatus status);
