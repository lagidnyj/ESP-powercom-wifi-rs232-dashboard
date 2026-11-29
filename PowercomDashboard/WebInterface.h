#pragma once

#include <ESP8266WebServer.h>

#include "UpsPoller.h"

void configureWebServer(ESP8266WebServer &server, UpsPoller &ups);
