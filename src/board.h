// Board selection and pin map. Each supported board is chosen at build time
// with one preprocessor define (build_flags in platformio.ini):
//
//   BOARD_ESP32_DEVKIT              ESP32 38-pin DevKit (ESP-WROOM-32)
//   BOARD_WAVESHARE_ESP32S3_8DI8RO  Waveshare ESP32-S3-ETH-8DI-8RO
//
// Everything that depends on the board is in this file and in the matching
// backend files (outputs.cpp, board.cpp). The rest of the firmware is shared.

#pragma once

#include <Arduino.h>

#if defined(BOARD_ESP32_DEVKIT) + defined(BOARD_WAVESHARE_ESP32S3_8DI8RO) != 1
#error "Select exactly one board with a BOARD_* build flag (see src/board.h)"
#endif

// Prepares the status LED (plain GPIO pins need a direction).
void boardStatusLedBegin();

// Switches the status LED on or off.
void boardStatusLed(bool on);

#if defined(BOARD_ESP32_DEVKIT)

constexpr const char* kBoardName = "ESP32 DevKit";
// Status LED: plain GPIO LED on GPIO 2.
constexpr uint8_t kStatusLedPin = 2;
constexpr bool kStatusLedIsRgb = false;
// BOOT button (Wi-Fi reset on hold).
constexpr uint8_t kBootButtonPin = 0;
// Buttons: start, pause/resume, reset. Active LOW with internal pull-up.
constexpr uint8_t kStartButtonPin = 27;
constexpr uint8_t kPauseButtonPin = 33;
constexpr uint8_t kResetButtonPin = 4;
constexpr bool kButtonActiveLow = true;
constexpr uint8_t kButtonMode = INPUT_PULLUP;
// Channel outputs: one GPIO per channel (channel 1 first), driven directly.
constexpr bool kOutputsViaI2c = false;
constexpr uint8_t kOutputPins[8] = {16, 17, 18, 19, 23, 25, 26, 32};
// I2C is not used on this board; pins 21 and 22 stay free.

#elif defined(BOARD_WAVESHARE_ESP32S3_8DI8RO)

constexpr const char* kBoardName = "Waveshare ESP32-S3-ETH-8DI-8RO";
// Status LED: WS2812 RGB LED on GPIO 38.
constexpr uint8_t kStatusLedPin = 38;
constexpr bool kStatusLedIsRgb = true;
// BOOT button (Wi-Fi reset on hold).
constexpr uint8_t kBootButtonPin = 0;
// Buttons on the digital inputs DI1 to DI3 (GPIO 4 to 6). The inputs are
// isolated. Polarity and pull mode are not stated in the documentation and
// must be checked on the board; these values are the first assumption.
constexpr uint8_t kStartButtonPin = 4;   // DI1
constexpr uint8_t kPauseButtonPin = 5;   // DI2
constexpr uint8_t kResetButtonPin = 6;   // DI3
constexpr bool kButtonActiveLow = false;
constexpr uint8_t kButtonMode = INPUT_PULLDOWN;
// Channel outputs: relays 1 to 8 on the TCA9554 I2C expander. Relay on = high
// output (assumption, to be checked on the board).
constexpr bool kOutputsViaI2c = true;
constexpr uint8_t kI2cSdaPin = 42;       // IO expander data
constexpr uint8_t kI2cSclPin = 41;       // IO expander clock
constexpr uint8_t kExpanderAddress = 0x20;  // TCA9554, address not in the docs
constexpr bool kRelayOnIsHigh = true;

#endif
