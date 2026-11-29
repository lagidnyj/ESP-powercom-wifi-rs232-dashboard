#pragma once

#include <Arduino.h>

#include "UpsPoller.h"

String makeUpsJson(const UpsPoller &ups, uint32_t now);
