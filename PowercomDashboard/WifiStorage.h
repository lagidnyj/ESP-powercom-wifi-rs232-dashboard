#pragma once

#include "WifiManager.h"

WifiLoadResult loadWifiCredentials(WifiCredentials &credentials);
bool saveWifiCredentials(const WifiCredentials &credentials);
