#include "outputs.h"

namespace {

// Output pin of each channel (channel 1 is index 0). Pins chosen on the
// ESP32 DevKit: marked "safe" or UART2 in the pinout, not strapping, not
// flash, not input-only, not I2C (21, 22).
constexpr uint8_t kOutputPins[kChannelCount] = {16, 17, 18, 19, 23, 25, 26, 32};

}  // namespace

void outputsBegin() {
  for (uint8_t i = 0; i < kChannelCount; i++) {
    digitalWrite(kOutputPins[i], LOW);
    pinMode(kOutputPins[i], OUTPUT);
    digitalWrite(kOutputPins[i], LOW);
  }
}

void outputsSet(const bool states[kChannelCount]) {
  for (uint8_t i = 0; i < kChannelCount; i++) {
    digitalWrite(kOutputPins[i], states[i] ? HIGH : LOW);
  }
}
