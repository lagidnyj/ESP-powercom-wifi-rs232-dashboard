#pragma once

#include <ESP8266WebServer.h>

#include "UpsPoller.h"
#include "WifiManager.h"
#include "MdnsService.h"

void configureWebServer(ESP8266WebServer &server, UpsPoller &ups, WifiManager &wifi,
                        MdnsService &mdns);
