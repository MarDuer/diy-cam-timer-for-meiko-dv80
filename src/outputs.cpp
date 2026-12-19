#include "outputs.h"

#include "board.h"

#if defined(BOARD_WAVESHARE_ESP32S3_8DI8RO)
#include <Wire.h>

namespace {

// TCA9554 registers.
constexpr uint8_t kRegOutput = 0x01;
constexpr uint8_t kRegConfig = 0x03;  // 1 = input, 0 = output

bool expanderAvailable = false;
uint8_t lastWritten = 0xFF;  // not yet written

bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(kExpanderAddress);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

}  // namespace

void outputsBegin() {
  // Relays off first: output register, then make the pins outputs.
  Wire.begin(kI2cSdaPin, kI2cSclPin);
  uint8_t offValue = kRelayOnIsHigh ? 0x00 : 0xFF;
  expanderAvailable = writeRegister(kRegOutput, offValue) &&
                      writeRegister(kRegConfig, 0x00);
  lastWritten = offValue;
  if (!expanderAvailable) {
    Serial.println("IO expander (TCA9554) not found on I2C");
  }
}

void outputsSet(const bool states[kChannelCount]) {
  uint8_t value = 0;
  for (uint8_t i = 0; i < kChannelCount; i++) {
    bool on = kRelayOnIsHigh ? states[i] : !states[i];
    if (on) value |= (1 << i);
  }
  if (value == lastWritten) return;
  if (writeRegister(kRegOutput, value)) {
    lastWritten = value;
    expanderAvailable = true;
  } else {
    expanderAvailable = false;
  }
}

#else  // BOARD_ESP32_DEVKIT

namespace {

// Output pin of each channel is kOutputPins (board.h).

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

#endif
