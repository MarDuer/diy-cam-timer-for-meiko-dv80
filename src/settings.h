// Persistent settings of the cam timer, stored in the ESP32 flash (NVS).

#pragma once

#include "cycle.h"

// Loads enabled flags and start/end times. Permanent flags are not stored.
// Without stored settings all channels stay disabled.
void loadChannels(Channel channels[kChannelCount]);

// Stores enabled flags and start/end times. Permanent flags are not stored.
void saveChannels(const Channel channels[kChannelCount]);

// Loads the cycle length in tenths of a second. Without a stored value the
// default (85.5 s) is returned.
uint16_t loadCycleDeciSec();

// Stores the cycle length in tenths of a second.
void saveCycleDeciSec(uint16_t cycleDs);
