// Network of the cam timer: home Wi-Fi (client) and the own access point,
// which is always on. The access point works without any router.

#pragma once

#include <Arduino.h>

struct NetworkStatus {
  bool staConnected;
  String staSsid;
  String staIp;
  String apName;
  String apIp;
};

// Starts the access point and connects to the stored home Wi-Fi, if any.
void networkBegin();

// Keeps mDNS (cam-timer.local) in step with the home Wi-Fi connection.
void networkLoop();

// Connects to a home Wi-Fi and stores the credentials on the board.
void networkConnect(const String& ssid, const String& password);

// Erases the stored home Wi-Fi credentials. The access point stays on.
void networkForget();

NetworkStatus networkStatus();
