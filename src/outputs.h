// Output module: drives the channel outputs.
// The ESP32 DevKit backend uses direct GPIO pins. Other boards get their own
// backend file with the same interface. GPIO 21 and 22 are not used: they are
// the default I2C pins and are kept free for the I2C bus of the later board.

#pragma once

#include <Arduino.h>

#include "cycle.h"

// Configures the output pins and switches all of them off. Call first in
// setup(), before anything else, so that all outputs are off after power-up.
void outputsBegin();

// Sets the outputs of all channels. states[i] is the state of channel i + 1.
void outputsSet(const bool states[kChannelCount]);
