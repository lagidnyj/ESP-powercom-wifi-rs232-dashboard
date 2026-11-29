#include "UpsPoller.h"

#include "Settings.h"

UpsPoller::UpsPoller(Stream &serial) : serial_(serial) {}

void UpsPoller::update(uint32_t now) {
  if (awaitingResponse_) {
    const uint32_t elapsed = static_cast<uint32_t>(now - lastPollMs_);
    if (elapsed <= UPS_RESPONSE_TIMEOUT_MS) {
      while (serial_.available() > 0) {
        const int value = serial_.read();
        if (value < 0) break;
        if (receivedBytes_ < UPS_FRAME_SIZE) {
          candidate_.bytes[receivedBytes_++] = static_cast<uint8_t>(value);
        } else {
          overflow_ = true;
        }
      }
    } else if (receivedBytes_ == UPS_FRAME_SIZE && serial_.available() > 0) {
      overflow_ = true;
    }

    if (elapsed >= UPS_RESPONSE_TIMEOUT_MS) {
      awaitingResponse_ = false;
      if (overflow_) {
        status_ = UpsPollStatus::InvalidFrame;
      } else if (receivedBytes_ != UPS_FRAME_SIZE) {
        status_ = UpsPollStatus::Timeout;
      } else if (!isValidUpsFrame(candidate_)) {
        status_ = UpsPollStatus::InvalidFrame;
      } else {
        lastFrame_ = candidate_;
        hasFrame_ = true;
        lastSuccessMs_ = now;
        status_ = UpsPollStatus::Ok;
      }
    }
  }

  if (!awaitingResponse_ &&
      (!pollStarted_ || static_cast<uint32_t>(now - lastPollMs_) >= UPS_POLL_INTERVAL_MS)) {
    while (serial_.available() > 0) {
      if (serial_.read() < 0) break;
    }
    receivedBytes_ = 0;
    overflow_ = false;
    lastPollMs_ = now;
    pollStarted_ = true;
    if (serial_.write(UPS_POLL_COMMAND) == 1) {
      awaitingResponse_ = true;
    } else {
      status_ = UpsPollStatus::WriteError;
    }
  }
}

const char *upsPollStatusName(UpsPollStatus status) {
  switch (status) {
    case UpsPollStatus::NotPolled: return "not_polled";
    case UpsPollStatus::Ok: return "ok";
    case UpsPollStatus::Timeout: return "timeout";
    case UpsPollStatus::InvalidFrame: return "invalid_frame";
    case UpsPollStatus::WriteError: return "write_error";
  }
  return "unknown";
}
