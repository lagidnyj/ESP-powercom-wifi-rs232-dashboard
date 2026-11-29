#pragma once

#include <stddef.h>
#include <stdint.h>

constexpr size_t UPS_FRAME_SIZE = 16;
constexpr uint8_t UPS_POLL_COMMAND = 0x01;

struct UpsFrame {
  uint8_t bytes[UPS_FRAME_SIZE];
};

bool isValidUpsFrame(const UpsFrame &frame);
bool isUpsOnBattery(const UpsFrame &frame);
