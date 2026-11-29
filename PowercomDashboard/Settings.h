#pragma once

#include <stdint.h>

constexpr uint32_t UPS_UART_BAUD = 1200;
constexpr uint32_t UPS_POLL_INTERVAL_MS = 1000;
constexpr uint32_t UPS_RESPONSE_TIMEOUT_MS = 500;
constexpr uint8_t UPS_DTR_PIN = 14;  // GPIO14, D5 on NodeMCU/Wemos D1 mini
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t WIFI_RECONNECT_GRACE_MS = 15000;
constexpr uint32_t WIFI_AP_RETRY_MS = 5000;
constexpr uint32_t WIFI_AP_SUCCESS_GRACE_MS = 20000;
constexpr uint32_t MDNS_RETRY_MS = 5000;
