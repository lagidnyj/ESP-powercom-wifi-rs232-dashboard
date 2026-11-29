#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

#define PROGMEM

extern uint32_t fakeMillis;
inline uint32_t millis() { return fakeMillis; }

class String {
 public:
  String() = default;
  String(const char *value) : value_(value) {}
  explicit String(unsigned int value) : value_(std::to_string(value)) {}
  explicit String(unsigned long value) : value_(std::to_string(value)) {}
  bool reserve(size_t size) { value_.reserve(size); return true; }
  String &operator+=(const char *value) { value_ += value; return *this; }
  String &operator+=(char value) { value_ += value; return *this; }
  String &operator+=(const String &value) { value_ += value.value_; return *this; }
  const char *c_str() const { return value_.c_str(); }
  size_t length() const { return value_.length(); }

 private:
  std::string value_;
};

class Stream {
 public:
  virtual ~Stream() = default;
  virtual int available() = 0;
  virtual int read() = 0;
  virtual size_t write(uint8_t value) = 0;
};
