#include "cycle.h"

bool channelOn(const Channel& ch, uint16_t tDs, bool cycleActive) {
  if (!ch.enabled) return false;
  if (ch.permanent) return true;
  if (!cycleActive) return false;
  if (ch.endDs <= ch.startDs) return false;
  return tDs >= ch.startDs && tDs < ch.endDs;
}

void Cycle::start(uint32_t nowMs) {
  if (running_) return;
  running_ = true;
  paused_ = false;
  startMs_ = nowMs;
  pausedTotalMs_ = 0;
  frozenDs_ = 0;
}

void Cycle::stop(uint32_t nowMs) {
  if (!running_) return;
  frozenDs_ = elapsedDs(nowMs);
  running_ = false;
  paused_ = false;
}

void Cycle::pause(uint32_t nowMs) {
  if (!active()) return;
  paused_ = true;
  pausedAtMs_ = nowMs;
}

void Cycle::resume(uint32_t nowMs) {
  if (!paused_) return;
  pausedTotalMs_ += nowMs - pausedAtMs_;
  paused_ = false;
}

void Cycle::reset() {
  running_ = false;
  paused_ = false;
  pausedTotalMs_ = 0;
  frozenDs_ = 0;
}

void Cycle::update(uint32_t nowMs) {
  if (active() && elapsedDs(nowMs) >= cycleDs_) {
    stop(nowMs);
  }
}

bool Cycle::setCycleDeciSec(uint16_t cycleDs) {
  if (running_) return false;
  cycleDs_ = cycleDs;
  return true;
}

uint16_t Cycle::elapsedDs(uint32_t nowMs) const {
  if (!running_) return frozenDs_;
  // Unsigned arithmetic stays correct across the millis() wrap-around.
  uint32_t reference = paused_ ? pausedAtMs_ : nowMs;
  uint32_t activeMs = (reference - startMs_) - pausedTotalMs_;
  uint32_t ds = activeMs / 100;
  return ds >= cycleDs_ ? cycleDs_ : static_cast<uint16_t>(ds);
}
