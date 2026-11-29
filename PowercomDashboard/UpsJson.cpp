#include "UpsJson.h"

String makeUpsJson(const UpsPoller &ups, uint32_t now) {
  String json;
  json.reserve(384);
  json += "{\"status\":\"";
  json += upsPollStatusName(ups.status());
  json += "\",\"polling\":";
  json += ups.isPolling() ? "true" : "false";
  json += ",\"data\":";

  const UpsFrame *frame = ups.lastFrame();
  if (frame == nullptr) {
    json += "null}";
    return json;
  }

  const uint8_t *b = frame->bytes;
  json += "{\"age_ms\":";
  json += String(static_cast<unsigned long>(static_cast<uint32_t>(now - ups.lastSuccessMs())));
  json += ",\"on_battery\":";
  json += isUpsOnBattery(*frame) ? "true" : "false";
  json += ",\"raw\":{\"load\":";
  json += String(static_cast<unsigned int>(b[0]));
  json += ",\"battery\":";
  json += String(static_cast<unsigned int>(b[1]));
  json += ",\"input_voltage\":";
  json += String(static_cast<unsigned int>(b[2]));
  json += ",\"output_voltage\":";
  json += String(static_cast<unsigned int>(b[3]));
  json += ",\"input_frequency\":";
  json += String(static_cast<unsigned int>(b[4]));
  json += ",\"version\":";
  json += String(static_cast<unsigned int>(b[5]));
  json += ",\"output_frequency\":";
  json += String(static_cast<unsigned int>(b[6]));
  json += ",\"status_a\":";
  json += String(static_cast<unsigned int>(b[9]));
  json += ",\"status_b\":";
  json += String(static_cast<unsigned int>(b[10]));
  json += ",\"model\":";
  json += String(static_cast<unsigned int>(b[11]));
  json += ",\"model_number\":";
  json += String(static_cast<unsigned int>(b[12]));
  json += ",\"frame\":[";
  for (size_t i = 0; i < UPS_FRAME_SIZE; ++i) {
    if (i != 0) json += ',';
    json += String(static_cast<unsigned int>(b[i]));
  }
  json += "]}}}";
  return json;
}
