// Cam timer firmware: access point and home Wi-Fi, web interface, persistent
// channel configuration, 85.5 s cycle.
//
// The board always runs its own access point "CamTimer" (password
// "password"). The configuration page is reachable at http://192.168.4.1 via
// the access point, and at http://cam-timer.local or the address shown in the
// serial output when the home Wi-Fi is connected. The home Wi-Fi is entered on
// the configuration page and stored on the board.
//
// Erasing the home Wi-Fi: hold the BOOT button (GPIO 0) for 3 seconds, or use
// "WLAN vergessen" on the configuration page.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>

#include "buttons.h"
#include "cycle.h"
#include "network.h"
#include "outputs.h"
#include "settings.h"
#include "web.h"

namespace {

// On-board LED of the ESP32 DevKit (GPIO 2).
constexpr uint8_t kLedPin = 2;
// BOOT button of the ESP32 DevKit (GPIO 0), active LOW.
constexpr uint8_t kButtonPin = 0;
constexpr uint32_t kButtonHoldMs = 3000;
constexpr uint32_t kBlinkIntervalMs = 500;
// Start button (DI1) of the cycle, active LOW: closing the machine handle or a
// button to GND starts a new cycle from zero.
constexpr uint8_t kStartInputPin = 27;
// Pause button, active LOW: toggles pause and resume of the running cycle.
constexpr uint8_t kPauseButtonPin = 33;
// Reset button, active LOW: stops the cycle and sets the time back to zero.
constexpr uint8_t kResetButtonPin = 4;

constexpr char kOtaHostName[] = "cam-timer";
// Password of OTA updates (same as the access point and the web interface).
constexpr char kOtaPassword[] = "password";

TimerState timer;
Button startButton(kStartInputPin);
Button pauseButton(kPauseButtonPin);
Button resetButton(kResetButtonPin);

bool ledOn = false;
uint32_t lastBlinkMs = 0;
uint32_t buttonPressedSinceMs = 0;

void updateLed() {
  if (millis() - lastBlinkMs >= kBlinkIntervalMs) {
    lastBlinkMs = millis();
    ledOn = !ledOn;
    digitalWrite(kLedPin, ledOn ? HIGH : LOW);
  }
}

void checkWifiButton() {
  if (digitalRead(kButtonPin) == LOW) {
    if (buttonPressedSinceMs == 0) {
      buttonPressedSinceMs = millis();
    } else if (millis() - buttonPressedSinceMs >= kButtonHoldMs) {
      Serial.println("Erasing the stored home Wi-Fi");
      networkForget();
      buttonPressedSinceMs = 0;
    }
  } else {
    buttonPressedSinceMs = 0;
  }
}

// Drives the channel outputs from the cycle state and the configuration.
void updateOutputs() {
  bool states[kChannelCount];
  uint16_t elapsed = timer.cycle.elapsedDs(millis());
  for (uint8_t i = 0; i < kChannelCount; i++) {
    states[i] = channelOn(timer.channels[i], elapsed, timer.cycle.active());
  }
  outputsSet(states);
}

// Start, pause and reset buttons. Each press acts once.
void checkButtons() {
  uint32_t now = millis();
  timer.startInputActive = startButton.down();
  if (startButton.pressed(now)) {
    timer.cycle.start(now);
  }
  if (pauseButton.pressed(now)) {
    if (timer.cycle.paused()) {
      timer.cycle.resume(now);
    } else {
      timer.cycle.pause(now);
    }
  }
  if (resetButton.pressed(now)) {
    timer.cycle.reset();
  }
}

}  // namespace

void setup() {
  // Outputs first: all channels off before any other start-up step.
  outputsBegin();

  pinMode(kLedPin, OUTPUT);
  pinMode(kButtonPin, INPUT_PULLUP);
  startButton.begin();
  pauseButton.begin();
  resetButton.begin();
  Serial.begin(115200);
  Serial.println("cam timer firmware started");

  networkBegin();

  ArduinoOTA.setHostname(kOtaHostName);
  ArduinoOTA.setPassword(kOtaPassword);
  ArduinoOTA.begin();

  // Mounts the web page; formats the filesystem if it is empty or broken.
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
  }

  loadChannels(timer.channels);
  timer.cycle.setCycleDeciSec(loadCycleDeciSec());
  webBegin(timer);
  Serial.println("Web server started");
}

void loop() {
  networkLoop();
  ArduinoOTA.handle();
  webHandle();
  timer.cycle.update(millis());
  checkButtons();
  updateOutputs();
  updateLed();
  checkWifiButton();
}
