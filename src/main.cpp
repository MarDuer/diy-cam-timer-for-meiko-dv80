// Cam timer firmware: Wi-Fi setup via access point, web interface on the
// local network, persistent channel configuration, 85.5 s cycle.
//
// Start: if no Wi-Fi is stored, the board opens the access point
// "CamTimer-Setup" (password "password"). Connect to it, open
// http://192.168.4.1 and enter the home Wi-Fi. Afterwards the board connects
// by itself and serves the configuration page at http://cam-timer.local.
//
// Erasing the Wi-Fi: hold the BOOT button (GPIO 0) for 3 seconds, or use the
// "forget" button on the status page. The board then restarts into setup.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiManager.h>

#include "cycle.h"
#include "settings.h"
#include "web.h"

namespace {

// On-board LED of the ESP32 DevKit (GPIO 2).
constexpr uint8_t kLedPin = 2;
// BOOT button of the ESP32 DevKit (GPIO 0), active LOW.
constexpr uint8_t kButtonPin = 0;
constexpr uint32_t kButtonHoldMs = 3000;
constexpr uint32_t kBlinkIntervalMs = 500;
// Start input (DI1) of the cycle, active LOW. Not wired yet; the cycle is
// started from the web interface for now.
constexpr uint8_t kStartInputPin = 27;

constexpr char kSetupApName[] = "CamTimer-Setup";
// Password of the setup access point and of OTA updates (WPA2 needs at least
// 8 characters).
constexpr char kSetupApPassword[] = "password";
constexpr char kOtaPassword[] = "password";
constexpr char kHostName[] = "cam-timer";

WiFiManager wifiManager;
TimerState timer;

bool ledOn = false;
uint32_t lastBlinkMs = 0;
uint32_t buttonPressedSinceMs = 0;

void forgetWifiAndRestart() {
  Serial.println("Erasing stored Wi-Fi, restarting into setup mode");
  wifiManager.resetSettings();
  delay(200);
  ESP.restart();
}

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
      forgetWifiAndRestart();
    }
  } else {
    buttonPressedSinceMs = 0;
  }
}

// A falling edge on the start input starts the cycle.
void checkStartInput() {
  bool active = digitalRead(kStartInputPin) == LOW;
  if (active && !timer.startInputActive) {
    timer.cycle.start(millis());
  }
  timer.startInputActive = active;
}

}  // namespace

void setup() {
  pinMode(kLedPin, OUTPUT);
  pinMode(kButtonPin, INPUT_PULLUP);
  pinMode(kStartInputPin, INPUT_PULLUP);
  Serial.begin(115200);
  Serial.println("cam timer firmware started");

  WiFi.setHostname(kHostName);
  // Blocks until connected. Without stored credentials it opens the setup
  // access point and waits for the user to enter the home Wi-Fi.
  if (!wifiManager.autoConnect(kSetupApName, kSetupApPassword)) {
    Serial.println("Wi-Fi setup failed, restarting");
    ESP.restart();
  }

  Serial.print("Connected, IP address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(kHostName)) {
    Serial.printf("Reachable at http://%s.local\n", kHostName);
  }

  ArduinoOTA.setHostname(kHostName);
  ArduinoOTA.setPassword(kOtaPassword);
  ArduinoOTA.begin();

  // Mounts the web page; formats the filesystem if it is empty or broken.
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
  }

  loadChannels(timer.channels);
  webBegin(timer);
  Serial.println("Web server started");
}

void loop() {
  ArduinoOTA.handle();
  webHandle();
  timer.cycle.update(millis());
  checkStartInput();
  updateLed();
  checkWifiButton();
}
