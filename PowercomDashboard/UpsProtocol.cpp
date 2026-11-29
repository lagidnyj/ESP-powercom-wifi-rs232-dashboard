#include "UpsProtocol.h"

bool isValidUpsFrame(const UpsFrame &frame) {
  return frame.bytes[7] == 0 && frame.bytes[8] == 0 && frame.bytes[11] == 'K';
}

bool isUpsOnBattery(const UpsFrame &frame) {
  return (frame.bytes[9] & 0x01) != 0;
}
