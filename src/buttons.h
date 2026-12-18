// Debounced push buttons. Active LOW: the button connects the pin to GND, the
// internal pull-up keeps it HIGH when released.

#pragma once

#include <Arduino.h>

class Button {
 public:
  explicit Button(uint8_t pin) : pin_(pin) {}

  void begin();

  // Returns true once per press: at the moment the level has been LOW for the
  // debounce time. Call it every loop.
  bool pressed(uint32_t nowMs);

  // Current electrical level of the pin: true when pressed.
  bool down() const;

 private:
  uint8_t pin_;
  bool stableLow_ = false;
  bool candidateLow_ = false;
  uint32_t candidateSinceMs_ = 0;
};
