#include "network.h"

#include <ESPmDNS.h>
#include <WiFi.h>

namespace {

constexpr char kHostName[] = "cam-timer";
constexpr char kApName[] = "CamTimer";
// Password of the access point and of the web interface (WPA2 needs at
// least 8 characters).
constexpr char kApPassword[] = "password";
constexpr uint32_t kConnectTimeoutMs = 15000;

bool mdnsStarted = false;

}  // namespace

void networkBegin() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(kHostName);
  WiFi.softAP(kApName, kApPassword);
  Serial.printf("Access point \"%s\" on %s\n", kApName,
                WiFi.softAPIP().toString().c_str());

  // Without arguments the stored home Wi-Fi credentials are used.
  WiFi.begin();
  uint32_t startMs = millis();
  while (WiFi.status() != WL_CONNECTED &&
         millis() - startMs < kConnectTimeoutMs) {
    delay(100);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Home Wi-Fi connected, IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("No home Wi-Fi, using the access point only");
  }
}

void networkLoop() {
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !mdnsStarted) {
    mdnsStarted = MDNS.begin(kHostName);
    if (mdnsStarted) {
      Serial.printf("Reachable at http://%s.local\n", kHostName);
    }
  } else if (!connected && mdnsStarted) {
    MDNS.end();
    mdnsStarted = false;
  }
}

void networkConnect(const String& ssid, const String& password) {
  // Connecting stores the credentials (persistent by default on ESP32).
  WiFi.begin(ssid.c_str(), password.c_str());
}

void networkForget() {
  // Erases the stored home Wi-Fi; false keeps the Wi-Fi radio and the
  // access point running.
  WiFi.disconnect(false, true);
}

NetworkStatus networkStatus() {
  NetworkStatus status;
  status.staConnected = WiFi.status() == WL_CONNECTED;
  status.staSsid = WiFi.SSID();
  status.staIp = status.staConnected ? WiFi.localIP().toString() : "";
  status.apName = kApName;
  status.apIp = WiFi.softAPIP().toString();
  return status;
}
