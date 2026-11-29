#pragma once

#include "WifiManager.h"

class EspWifiBackend : public WifiBackend {
 public:
  void begin();
  WifiLoadResult load(WifiCredentials &credentials) override;
  bool save(const WifiCredentials &credentials) override;
  bool connect(const WifiCredentials &credentials) override;
  bool connected() override;
  bool startAccessPoint() override;
  bool stopAccessPoint() override;
};
