#pragma once

#include <Arduino.h>

#include <functional>
#include <map>
#include <string>

enum HTTPMethod { HTTP_GET, HTTP_POST };

struct FakeClient {
  int local = 1;
  int localIP() const { return local; }
};

class ESP8266WebServer {
 public:
  void on(const char *path, HTTPMethod method, std::function<void()> handler) {
    handlers_[std::make_pair(std::string(path), method)] = handler;
  }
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
  FakeClient &client() { return client_; }
  bool hasArg(const char *name) const { return args_.count(name) != 0; }
  String arg(const char *name) const {
    auto argument = args_.find(name);
    return argument == args_.end() ? String("") : String(argument->second.c_str());
  }
  bool request(const char *path, HTTPMethod method = HTTP_GET,
               const std::map<std::string, std::string> &args = {}) {
    auto handler = handlers_.find(std::make_pair(std::string(path), method));
    if (handler == handlers_.end()) return false;
    headers.clear();
    args_ = args;
    handler->second();
    return true;
  }

  int statusCode = 0;
  std::string contentType;
  std::string body;
  std::map<std::string, std::string> headers;

 private:
  FakeClient client_;
  std::map<std::string, std::string> args_;
  std::map<std::pair<std::string, HTTPMethod>, std::function<void()>> handlers_;
};
