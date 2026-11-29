#pragma once

#include <ESP8266WiFi.h>

#include <functional>
#include <string>

class FakeMDNS {
 public:
  bool begin(const char *hostname, const IPAddress &ip) {
    ++begins;
    name = hostname;
    address = ip;
    return beginResult;
  }
  bool setHostProbeResultCallback(std::function<void(const char *, bool)> callback) {
    probe = callback;
    return callbackResult;
  }
  bool addService(const char *service, const char *protocol, uint16_t port) {
    serviceName = service;
    protocolName = protocol;
    servicePort = port;
    return serviceResult;
  }
  bool close() { ++closes; return true; }
  bool update() { ++updates; return updateResult; }
  void probeResult(bool result) { if (probe) probe(name.c_str(), result); }

  bool beginResult = true, callbackResult = true, serviceResult = true, updateResult = true;
  int begins = 0, closes = 0, updates = 0;
  uint16_t servicePort = 0;
  std::string name, serviceName, protocolName;
  IPAddress address;
  std::function<void(const char *, bool)> probe;
};

extern FakeMDNS MDNS;
