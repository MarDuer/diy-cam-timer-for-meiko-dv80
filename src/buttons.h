// Debounced push buttons. The polarity and the pull mode come from the board
// (see board.h).

#pragma once

#include <Arduino.h>

class Button {
 public:
  // activeLow: the press pulls the pin LOW (true) or HIGH (false).
  // mode: INPUT_PULLUP or INPUT_PULLDOWN, matching the wiring.
  Button(uint8_t pin, bool activeLow, uint8_t mode)
      : pin_(pin), activeLow_(activeLow), mode_(mode) {}

  void begin();

  // Returns true once per press: at the moment the level has been active for
  // the debounce time. Call it every loop.
  bool pressed(uint32_t nowMs);

  // Current electrical state of the button: true while pressed.
  bool down() const;

 private:
  bool levelActive() const;

  uint8_t pin_;
  bool activeLow_;
  uint8_t mode_;
  bool stableActive_ = false;
  bool candidateActive_ = false;
  uint32_t candidateSinceMs_ = 0;
};
