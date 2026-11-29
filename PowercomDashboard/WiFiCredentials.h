#pragma once

#if __has_include("Secrets.h")
#include "Secrets.h"
#endif

#ifndef UPS_WIFI_SSID
#define UPS_WIFI_SSID ""
#endif
#ifndef UPS_WIFI_PASSWORD
#define UPS_WIFI_PASSWORD ""
#endif

#ifndef UPS_SETUP_AP_PASSWORD
#error "Set a unique UPS_SETUP_AP_PASSWORD in PowercomDashboard/Secrets.h"
#endif

static_assert(sizeof(UPS_SETUP_AP_PASSWORD) >= 13 && sizeof(UPS_SETUP_AP_PASSWORD) <= 64,
              "UPS_SETUP_AP_PASSWORD must be a unique 12-63 byte password");
