// Cam timer firmware: Wi-Fi setup via access point, then a web page on the
// local network.
//
// Start: if no Wi-Fi is stored, the board opens the access point
// "CamTimer-Setup". Connect to it, open http://192.168.4.1 and enter the home
// Wi-Fi. The credentials are stored on the board; later the board connects
// by itself and shows its status page at http://cam-timer.local.
//
// Erasing the Wi-Fi: hold the BOOT button (GPIO 0) for 3 seconds, or use the
// "forget" button on the status page. The board then restarts into setup.
//
// Firmware updates over the network: `mise run fw:ota` (OTA, password in
// kOtaPassword). The first update with OTA support must be done over USB.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>

namespace {

// On-board LED of the ESP32 DevKit (GPIO 2).
constexpr uint8_t kLedPin = 2;
// BOOT button of the ESP32 DevKit (GPIO 0), active LOW.
constexpr uint8_t kButtonPin = 0;
constexpr uint32_t kButtonHoldMs = 3000;
constexpr uint32_t kBlinkIntervalMs = 500;

constexpr char kSetupApName[] = "CamTimer-Setup";
// Password of the setup access point (WPA2, at least 8 characters).
constexpr char kSetupApPassword[] = "password";
// Password for over-the-air updates (see platformio.ini, env esp32dev-ota).
constexpr char kOtaPassword[] = "password";
constexpr char kHostName[] = "cam-timer";

WiFiManager wifiManager;
WebServer server(80);

bool ledOn = false;
uint32_t lastBlinkMs = 0;
uint32_t buttonPressedSinceMs = 0;

void forgetWifiAndRestart() {
  Serial.println("Erasing stored Wi-Fi, restarting into setup mode");
  wifiManager.resetSettings();
  delay(200);
  ESP.restart();
}

void handleStatusPage() {
  String html =
      "<!doctype html><html><head><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>Cam timer</title></head><body style='font-family:sans-serif'>"
      "<h1>Cam timer</h1>";
  html += "<p>Wi-Fi: " + WiFi.SSID() + "</p>";
  html += "<p>IP address: " + WiFi.localIP().toString() + "</p>";
  html += "<p>Uptime: " + String(millis() / 1000) + " s</p>";
  html +=
      "<form method='post' action='/forget'>"
      "<button>Forget Wi-Fi and restart setup</button></form>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleForget() {
  server.send(200, "text/html",
              "<p>Wi-Fi settings erased. The board restarts into setup mode.</p>");
  server.client().flush();
  delay(500);
  forgetWifiAndRestart();
}

void updateLed() {
  if (millis() - lastBlinkMs >= kBlinkIntervalMs) {
    lastBlinkMs = millis();
    ledOn = !ledOn;
    digitalWrite(kLedPin, ledOn ? HIGH : LOW);
  }
}

void checkButton() {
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

}  // namespace

void setup() {
  pinMode(kLedPin, OUTPUT);
  pinMode(kButtonPin, INPUT_PULLUP);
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

  server.on("/", HTTP_GET, handleStatusPage);
  server.on("/forget", HTTP_POST, handleForget);
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  ArduinoOTA.handle();
  server.handleClient();
  updateLed();
  checkButton();
}
