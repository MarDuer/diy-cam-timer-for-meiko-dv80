// Output module: drives the channel outputs. The backend is chosen by the
// board (see board.h):
//   ESP32 DevKit:          one GPIO pin per channel
//   Waveshare ESP32-S3:    eight relays on the TCA9554 I2C IO expander

#pragma once

#include <Arduino.h>

#include "cycle.h"

// Configures the outputs and switches all of them off. Call first in setup(),
// before anything else, so that all outputs are off after power-up.
void outputsBegin();

// Sets the outputs of all channels. states[i] is the state of channel i + 1.
void outputsSet(const bool states[kChannelCount]);
