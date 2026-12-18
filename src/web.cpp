#include "web.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>

#include "network.h"
#include "settings.h"

namespace {

// Basic auth: user name "admin", password as in kWebPassword.
constexpr char kWebUser[] = "admin";
constexpr char kWebPassword[] = "password";
constexpr char kPagePath[] = "/index.html";

WebServer server(80);
TimerState* state = nullptr;

// Returns false and answers with the auth challenge when the password is wrong.
bool requireAuth() {
  if (server.authenticate(kWebUser, kWebPassword)) return true;
  server.requestAuthentication(BASIC_AUTH, "Cam timer");
  return false;
}

void sendJson(int code, const JsonDocument& doc) {
  String body;
  serializeJson(doc, body);
  server.send(code, "application/json", body);
}

void sendError(int code, const char* message) {
  JsonDocument doc;
  doc["error"] = message;
  sendJson(code, doc);
}

void writeConfig(JsonDocument& doc) {
  JsonArray channels = doc["channels"].to<JsonArray>();
  for (uint8_t i = 0; i < kChannelCount; i++) {
    const Channel& ch = state->channels[i];
    JsonObject obj = channels.add<JsonObject>();
    obj["channel"] = i + 1;
    obj["enabled"] = ch.enabled;
    obj["permanent"] = ch.permanent;
    obj["start"] = ch.startDs / 10.0f;
    obj["end"] = ch.endDs / 10.0f;
  }
}

void writeStatus(JsonDocument& doc) {
  uint32_t now = millis();
  bool running = state->cycle.running();
  uint16_t elapsed = state->cycle.elapsedDs(now);

  doc["running"] = running;
  doc["paused"] = state->cycle.paused();
  doc["elapsedSec"] = elapsed / 10.0f;
  doc["cycleSec"] = state->cycle.cycleDeciSec() / 10.0f;
  doc["di1"] = state->startInputActive;
  JsonArray outputs = doc["outputs"].to<JsonArray>();
  for (uint8_t i = 0; i < kChannelCount; i++) {
    outputs.add(channelOn(state->channels[i], elapsed, state->cycle.active()));
  }
}

// Converts seconds into tenths of a second. Returns false when the value is
// outside 0 to the cycle length.
bool toDeciSec(float sec, uint16_t cycleDs, uint16_t& out) {
  if (sec < 0.0f || sec > cycleDs / 10.0f) return false;
  out = static_cast<uint16_t>(lroundf(sec * 10.0f));
  return true;
}

void handleIndex() {
  if (!requireAuth()) return;
  File page = LittleFS.open(kPagePath, "r");
  if (!page) {
    sendError(500, "index.html missing on the board: run mise run fw:uploadfs");
    return;
  }
  server.streamFile(page, "text/html");
  page.close();
}

void handleGetConfig() {
  if (!requireAuth()) return;
  JsonDocument doc;
  writeConfig(doc);
  sendJson(200, doc);
}

void handlePostConfig() {
  if (!requireAuth()) return;

  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) {
    sendError(400, "invalid JSON");
    return;
  }
  JsonArrayConst channels = in["channels"].as<JsonArrayConst>();
  if (channels.isNull() || channels.size() != kChannelCount) {
    sendError(400, "channels must contain exactly 8 entries");
    return;
  }

  // Validate everything before changing anything.
  Channel next[kChannelCount];
  uint8_t index = 0;
  for (JsonObjectConst obj : channels) {
    if (!obj["start"].is<float>() || !obj["end"].is<float>() ||
        !obj["enabled"].is<bool>() || !obj["permanent"].is<bool>()) {
      sendError(400, "each channel needs enabled, permanent, start and end");
      return;
    }
    Channel& ch = next[index++];
    ch.enabled = obj["enabled"].as<bool>();
    ch.permanent = obj["permanent"].as<bool>();
    uint16_t cycleDs = state->cycle.cycleDeciSec();
    if (!toDeciSec(obj["start"].as<float>(), cycleDs, ch.startDs) ||
        !toDeciSec(obj["end"].as<float>(), cycleDs, ch.endDs)) {
      sendError(400, "start and end must be between 0 and the cycle length");
      return;
    }
    if (ch.endDs > cycleDs) {
      String message = "channel " + String(index) + ": end is after the cycle length";
      sendError(400, message.c_str());
      return;
    }
    if (ch.endDs < ch.startDs) {
      sendError(400, "end must not be before start");
      return;
    }
  }

  // Apply the new configuration and store the persistent part on the board.
  for (uint8_t i = 0; i < kChannelCount; i++) {
    state->channels[i] = next[i];
  }
  saveChannels(state->channels);

  JsonDocument out;
  writeConfig(out);
  sendJson(200, out);
}

void handleGetStatus() {
  if (!requireAuth()) return;
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void handleStart() {
  if (!requireAuth()) return;
  state->cycle.start(millis());
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void handleStop() {
  if (!requireAuth()) return;
  state->cycle.stop(millis());
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void writeWifi(JsonDocument& doc) {
  NetworkStatus status = networkStatus();
  JsonObject ap = doc["ap"].to<JsonObject>();
  ap["ssid"] = status.apName;
  ap["ip"] = status.apIp;
  JsonObject sta = doc["sta"].to<JsonObject>();
  sta["connected"] = status.staConnected;
  sta["ssid"] = status.staSsid;
  sta["ip"] = status.staIp;
}

void handleGetWifi() {
  if (!requireAuth()) return;
  JsonDocument doc;
  writeWifi(doc);
  sendJson(200, doc);
}

void handlePostWifi() {
  if (!requireAuth()) return;
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) {
    sendError(400, "invalid JSON");
    return;
  }
  String ssid = in["ssid"] | "";
  String password = in["password"] | "";
  if (ssid.isEmpty() || ssid.length() > 32) {
    sendError(400, "network name must have 1 to 32 characters");
    return;
  }
  if (password.length() > 63) {
    sendError(400, "password must have at most 63 characters");
    return;
  }
  networkConnect(ssid, password);
  JsonDocument doc;
  writeWifi(doc);
  sendJson(200, doc);
}

void handleForgetWifi() {
  if (!requireAuth()) return;
  networkForget();
  JsonDocument doc;
  writeWifi(doc);
  sendJson(200, doc);
}

void handlePause() {
  if (!requireAuth()) return;
  state->cycle.pause(millis());
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void handleReset() {
  if (!requireAuth()) return;
  state->cycle.reset();
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void handleResume() {
  if (!requireAuth()) return;
  state->cycle.resume(millis());
  JsonDocument doc;
  writeStatus(doc);
  sendJson(200, doc);
}

void writeService(JsonDocument& doc) {
  doc["cycleSec"] = state->cycle.cycleDeciSec() / 10.0f;
  doc["defaultSec"] = kDefaultCycleDeciSec / 10.0f;
  doc["running"] = state->cycle.running();
}

// Checks that no channel ends after the given cycle length. Returns false and
// answers with an error otherwise.
bool channelsFitCycle(uint16_t cycleDs) {
  for (uint8_t i = 0; i < kChannelCount; i++) {
    if (state->channels[i].endDs > cycleDs) {
      String message = "channel " + String(i + 1) + " ends after the new cycle length";
      sendError(400, message.c_str());
      return false;
    }
  }
  return true;
}

// Applies a cycle length (tenths of a second) and stores it on the board.
void applyCycleLength(uint16_t cycleDs) {
  state->cycle.setCycleDeciSec(cycleDs);
  saveCycleDeciSec(cycleDs);
  JsonDocument doc;
  writeService(doc);
  sendJson(200, doc);
}

void handleGetService() {
  if (!requireAuth()) return;
  JsonDocument doc;
  writeService(doc);
  sendJson(200, doc);
}

void handlePostService() {
  if (!requireAuth()) return;
  if (state->cycle.running()) {
    sendError(409, "stop the cycle before changing the cycle length");
    return;
  }
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) {
    sendError(400, "invalid JSON");
    return;
  }
  if (!in["cycleSec"].is<float>()) {
    sendError(400, "cycleSec must be a number");
    return;
  }
  float sec = in["cycleSec"].as<float>();
  if (!(sec > 0.0f) || sec > 6553.5f) {
    sendError(400, "cycleSec must be greater than 0 and at most 6553.5");
    return;
  }
  uint16_t cycleDs = static_cast<uint16_t>(lroundf(sec * 10.0f));
  if (cycleDs == 0) {
    sendError(400, "cycleSec must be at least 0.1");
    return;
  }
  if (!channelsFitCycle(cycleDs)) return;
  applyCycleLength(cycleDs);
}

void handleResetService() {
  if (!requireAuth()) return;
  if (state->cycle.running()) {
    sendError(409, "stop the cycle before changing the cycle length");
    return;
  }
  if (!channelsFitCycle(kDefaultCycleDeciSec)) return;
  applyCycleLength(kDefaultCycleDeciSec);
}

void handleNotFound() {
  if (!requireAuth()) return;
  sendError(404, "not found");
}

}  // namespace

void webBegin(TimerState& timerState) {
  state = &timerState;

  // Basic auth needs the Authorization header to be collected by the server.
  const char* headerKeys[] = {"Authorization"};
  server.collectHeaders(headerKeys, 1);

  server.on("/", HTTP_GET, handleIndex);
  server.on("/api/config", HTTP_GET, handleGetConfig);
  server.on("/api/config", HTTP_POST, handlePostConfig);
  server.on("/api/status", HTTP_GET, handleGetStatus);
  server.on("/api/start", HTTP_POST, handleStart);
  server.on("/api/stop", HTTP_POST, handleStop);
  server.on("/api/pause", HTTP_POST, handlePause);
  server.on("/api/resume", HTTP_POST, handleResume);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/service", HTTP_GET, handleGetService);
  server.on("/api/service", HTTP_POST, handlePostService);
  server.on("/api/service/reset", HTTP_POST, handleResetService);
  server.on("/api/wifi", HTTP_GET, handleGetWifi);
  server.on("/api/wifi", HTTP_POST, handlePostWifi);
  server.on("/api/wifi/forget", HTTP_POST, handleForgetWifi);
  server.onNotFound(handleNotFound);
  server.begin();
}

void webHandle() { server.handleClient(); }
