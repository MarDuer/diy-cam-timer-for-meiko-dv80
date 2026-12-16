// Persistent settings of the cam timer, stored in the ESP32 flash (NVS).

#pragma once

#include "cycle.h"

// Loads enabled flags and start/end times. Permanent flags are not stored.
// Without stored settings all channels stay disabled.
void loadChannels(Channel channels[kChannelCount]);

// Stores enabled flags and start/end times. Permanent flags are not stored.
void saveChannels(const Channel channels[kChannelCount]);
