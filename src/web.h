// Web interface of the cam timer: configuration page and JSON API.
// Every request requires the password (HTTP basic auth).

#pragma once

#include "cycle.h"

// Starts the web server. Requires LittleFS to be mounted for the page.
void webBegin(TimerState& state);

// Handles pending HTTP requests. Call from loop().
void webHandle();
