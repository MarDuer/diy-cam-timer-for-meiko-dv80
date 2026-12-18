#include "buttons.h"

namespace {

// A level must stay for this long before it counts as a press or release.
constexpr uint32_t kDebounceMs = 30;

}  // namespace

void Button::begin() { pinMode(pin_, INPUT_PULLUP); }

bool Button::pressed(uint32_t nowMs) {
  bool low = digitalRead(pin_) == LOW;
  if (low != candidateLow_) {
    candidateLow_ = low;
    candidateSinceMs_ = nowMs;
  }
  if (candidateLow_ != stableLow_ && nowMs - candidateSinceMs_ >= kDebounceMs) {
    stableLow_ = candidateLow_;
    return stableLow_;
  }
  return false;
}

bool Button::down() const { return digitalRead(pin_) == LOW; }
