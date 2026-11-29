#pragma once

#include <algorithm>
#include <stdint.h>
#include <string.h>

class FakeEEPROM {
 public:
  FakeEEPROM() { clear(); }
  void clear() {
    std::fill(storage, storage + sizeof(storage), 0xff);
    std::fill(buffer, buffer + sizeof(buffer), 0xff);
    commitResult = true;
    commits = 0;
  }
  void begin(size_t size) {
    size_ = size;
    memcpy(buffer, storage, size);
  }
  template <typename T> T &get(int address, T &value) {
    memcpy(&value, buffer + address, sizeof(T));
    return value;
  }
  template <typename T> const T &put(int address, const T &value) {
    memcpy(buffer + address, &value, sizeof(T));
    return value;
  }
  bool commit() {
    ++commits;
    if (!commitResult) return false;
    memcpy(storage, buffer, size_);
    return true;
  }

  uint8_t storage[256];
  uint8_t buffer[256];
  size_t size_ = 0;
  bool commitResult = true;
  int commits = 0;
};

extern FakeEEPROM EEPROM;
