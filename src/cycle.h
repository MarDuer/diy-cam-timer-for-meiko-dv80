// Cycle logic of the cam timer: channel outputs and the cycle.
// Pure logic, no hardware access, so it can be tested without the board.

#pragma once

#include <Arduino.h>

constexpr uint8_t kChannelCount = 8;
// Default length of one cycle in tenths of a second (85.5 s, the machine).
constexpr uint16_t kDefaultCycleDeciSec = 855;

struct Channel {
  bool enabled = false;
  // Runtime only, never stored: all outputs are off after power-up.
  bool permanent = false;
  uint16_t startDs = 0;  // start within the cycle, tenths of a second
  uint16_t endDs = 0;    // end within the cycle, tenths of a second
};

// True when the output of a channel should be on at time tDs (tenths of a
// second into the cycle). cycleActive is true while the cycle runs and is not
// paused.
bool channelOn(const Channel& ch, uint16_t tDs, bool cycleActive);

class Cycle {
 public:
  // Starts a cycle at time nowMs. Ignored while a cycle is running.
  void start(uint32_t nowMs);
  // Stops the cycle and freezes the elapsed time.
  void stop(uint32_t nowMs);
  // Freezes the cycle time. The outputs are off while paused. Ignored when not running.
  void pause(uint32_t nowMs);
  // Continues a paused cycle from the same point.
  void resume(uint32_t nowMs);
  // Ends the cycle by itself when the cycle length is reached.
  void update(uint32_t nowMs);
  // Stops the cycle and sets the cycle time back to zero.
  void reset();

  // Length of the cycle in tenths of a second. Can only change while idle.
  // Returns false when a cycle is running or paused.
  bool setCycleDeciSec(uint16_t cycleDs);
  uint16_t cycleDeciSec() const { return cycleDs_; }

  bool running() const { return running_; }
  bool paused() const { return paused_; }
  // Running and not paused: the cycle time advances and outputs follow it.
  bool active() const { return running_ && !paused_; }
  uint16_t elapsedDs(uint32_t nowMs) const;

 private:
  bool running_ = false;
  bool paused_ = false;
  uint32_t startMs_ = 0;
  uint32_t pausedAtMs_ = 0;
  uint32_t pausedTotalMs_ = 0;
  uint16_t frozenDs_ = 0;
  uint16_t cycleDs_ = kDefaultCycleDeciSec;
};

struct TimerState {
  Channel channels[kChannelCount];
  Cycle cycle;
  bool startInputActive = false;
};
