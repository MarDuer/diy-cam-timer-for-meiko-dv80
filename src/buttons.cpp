#include "buttons.h"

namespace {

// A level must stay for this long before it counts as a press or release.
constexpr uint32_t kDebounceMs = 30;

}  // namespace

void Button::begin() { pinMode(pin_, mode_); }

bool Button::levelActive() const {
  bool high = digitalRead(pin_) == HIGH;
  return activeLow_ ? !high : high;
}

bool Button::pressed(uint32_t nowMs) {
  bool active = levelActive();
  if (active != candidateActive_) {
    candidateActive_ = active;
    candidateSinceMs_ = nowMs;
  }
  if (candidateActive_ != stableActive_ &&
      nowMs - candidateSinceMs_ >= kDebounceMs) {
    stableActive_ = candidateActive_;
    return stableActive_;
  }
  return false;
}

bool Button::down() const { return levelActive(); }
