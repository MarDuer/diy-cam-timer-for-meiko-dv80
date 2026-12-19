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

#include "board.h"
#include "buttons.h"
#include "cycle.h"
#include "network.h"
#include "outputs.h"
#include "settings.h"
#include "web.h"

namespace {

constexpr uint32_t kButtonHoldMs = 3000;
constexpr uint32_t kBlinkIntervalMs = 500;

constexpr char kOtaHostName[] = "cam-timer";
// Password of OTA updates (same as the access point and the web interface).
constexpr char kOtaPassword[] = "password";

TimerState timer;
// Start button: starts a new cycle from zero (machine handle or a button).
Button startButton(kStartButtonPin, kButtonActiveLow, kButtonMode);
// Pause button: toggles pause and resume of the running cycle.
Button pauseButton(kPauseButtonPin, kButtonActiveLow, kButtonMode);
// Reset button: stops the cycle and sets the time back to zero.
Button resetButton(kResetButtonPin, kButtonActiveLow, kButtonMode);

bool ledOn = false;
uint32_t lastBlinkMs = 0;
uint32_t buttonPressedSinceMs = 0;

void updateLed() {
  if (millis() - lastBlinkMs >= kBlinkIntervalMs) {
    lastBlinkMs = millis();
    ledOn = !ledOn;
    boardStatusLed(ledOn);
  }
}

void checkWifiButton() {
  if (digitalRead(kBootButtonPin) == LOW) {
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

  boardStatusLedBegin();
  pinMode(kBootButtonPin, INPUT_PULLUP);
  startButton.begin();
  pauseButton.begin();
  resetButton.begin();
  Serial.begin(115200);
  Serial.printf("cam timer firmware started (%s)\n", kBoardName);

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
