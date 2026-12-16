#include "cycle.h"

bool channelOn(const Channel& ch, uint16_t tDs, bool cycleRunning) {
  if (!ch.enabled) return false;
  if (ch.permanent) return true;
  if (!cycleRunning) return false;
  if (ch.endDs <= ch.startDs) return false;
  return tDs >= ch.startDs && tDs < ch.endDs;
}

void Cycle::start(uint32_t nowMs) {
  if (running_) return;
  running_ = true;
  startMs_ = nowMs;
}

void Cycle::stop(uint32_t nowMs) {
  if (!running_) return;
  frozenDs_ = elapsedDs(nowMs);
  running_ = false;
}

void Cycle::update(uint32_t nowMs) {
  if (running_ && elapsedDs(nowMs) >= kCycleDeciSec) {
    stop(nowMs);
  }
}

uint16_t Cycle::elapsedDs(uint32_t nowMs) const {
  if (!running_) return frozenDs_;
  // Unsigned subtraction stays correct across the millis() wrap-around.
  uint32_t ds = (nowMs - startMs_) / 100;
  return ds >= kCycleDeciSec ? kCycleDeciSec : static_cast<uint16_t>(ds);
}
