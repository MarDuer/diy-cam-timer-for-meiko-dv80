// Cycle logic of the cam timer: channel outputs and the 85.5 s cycle.
// Pure logic, no hardware access, so it can be tested without the board.

#pragma once

#include <Arduino.h>

constexpr uint8_t kChannelCount = 8;
// Length of one cycle in tenths of a second (85.5 s).
constexpr uint16_t kCycleDeciSec = 855;

struct Channel {
  bool enabled = false;
  // Runtime only, never stored: all outputs are off after power-up.
  bool permanent = false;
  uint16_t startDs = 0;  // start within the cycle, tenths of a second
  uint16_t endDs = 0;    // end within the cycle, tenths of a second
};

// True when the output of a channel should be on at time tDs (tenths of a
// second into the cycle) for the given cycle state.
bool channelOn(const Channel& ch, uint16_t tDs, bool cycleRunning);

class Cycle {
 public:
  // Starts a cycle at time nowMs. Ignored while a cycle is running.
  void start(uint32_t nowMs);
  // Stops the cycle and freezes the elapsed time.
  void stop(uint32_t nowMs);
  // Ends the cycle by itself after kCycleDeciSec.
  void update(uint32_t nowMs);

  bool running() const { return running_; }
  uint16_t elapsedDs(uint32_t nowMs) const;

 private:
  bool running_ = false;
  uint32_t startMs_ = 0;
  uint16_t frozenDs_ = 0;
};

struct TimerState {
  Channel channels[kChannelCount];
  Cycle cycle;
  bool startInputActive = false;
};
