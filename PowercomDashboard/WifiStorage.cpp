#include "WifiStorage.h"

#include <EEPROM.h>
#include <stddef.h>
#include <string.h>

namespace {
struct Record {
  char magic[4];
  WifiCredentials credentials;
  uint32_t checksum;
};

uint32_t checksum(const Record &record) {
  const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&record);
  uint32_t hash = 2166136261u;
  for (size_t i = 0; i < offsetof(Record, checksum); ++i) {
    hash = (hash ^ bytes[i]) * 16777619u;
  }
  return hash;
}
}

WifiLoadResult loadWifiCredentials(WifiCredentials &credentials) {
  EEPROM.begin(sizeof(Record));
  Record record = {};
  EEPROM.get(0, record);
  const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&record);
  bool empty = true;
  for (size_t i = 0; i < sizeof(record); ++i) {
    if (bytes[i] != 0xff) empty = false;
  }
  if (empty) return WifiLoadResult::Missing;
  if (memcmp(record.magic, "UPS1", sizeof(record.magic)) != 0 ||
      record.checksum != checksum(record) ||
      memchr(record.credentials.ssid, '\0', sizeof(record.credentials.ssid)) == nullptr ||
      memchr(record.credentials.password, '\0', sizeof(record.credentials.password)) == nullptr ||
      !makeWifiCredentials(credentials, record.credentials.ssid, record.credentials.password)) {
    return WifiLoadResult::Error;
  }
  return WifiLoadResult::Loaded;
}

bool saveWifiCredentials(const WifiCredentials &credentials) {
  WifiCredentials validated = {};
  if (memchr(credentials.ssid, '\0', sizeof(credentials.ssid)) == nullptr ||
      memchr(credentials.password, '\0', sizeof(credentials.password)) == nullptr ||
      !makeWifiCredentials(validated, credentials.ssid, credentials.password)) return false;
  Record record = {};
  memcpy(record.magic, "UPS1", sizeof(record.magic));
  record.credentials = validated;
  record.checksum = checksum(record);
  EEPROM.begin(sizeof(record));
  EEPROM.put(0, record);
  return EEPROM.commit();
}
