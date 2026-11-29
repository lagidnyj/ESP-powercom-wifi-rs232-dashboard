#pragma once

#include <Arduino.h>

#include <functional>
#include <map>
#include <string>

class ESP8266WebServer {
 public:
  void on(const char *path, std::function<void()> handler) { handlers_[path] = handler; }
  void sendHeader(const char *name, const char *value) { headers[name] = value; }
  void send_P(int code, const char *type, const char *content) {
    statusCode = code;
    contentType = type;
    body = content;
  }
  void send(int code, const char *type, const String &content) {
    statusCode = code;
    contentType = type;
    body = content.c_str();
  }
  bool request(const char *path) {
    auto handler = handlers_.find(path);
    if (handler == handlers_.end()) return false;
    headers.clear();
    handler->second();
    return true;
  }

  int statusCode = 0;
  std::string contentType;
  std::string body;
  std::map<std::string, std::string> headers;

 private:
  std::map<std::string, std::function<void()>> handlers_;
};
