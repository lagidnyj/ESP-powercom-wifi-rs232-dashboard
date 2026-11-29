#pragma once

#include <stdint.h>

constexpr uint32_t UPS_UART_BAUD = 1200;
constexpr uint32_t UPS_POLL_INTERVAL_MS = 1000;
constexpr uint32_t UPS_RESPONSE_TIMEOUT_MS = 500;
constexpr uint8_t UPS_DTR_PIN = 14;  // GPIO14, D5 on NodeMCU/Wemos D1 mini
