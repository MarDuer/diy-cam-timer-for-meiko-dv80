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
constexpr float kCycleSeconds = kCycleDeciSec / 10.0f;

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
  doc["cycleSec"] = kCycleSeconds;
  doc["di1"] = state->startInputActive;
  JsonArray outputs = doc["outputs"].to<JsonArray>();
  for (uint8_t i = 0; i < kChannelCount; i++) {
    outputs.add(channelOn(state->channels[i], elapsed, state->cycle.active()));
  }
}

// Converts seconds (0.0 to 85.5) into tenths of a second. Returns false when
// the value is out of range.
bool toDeciSec(float sec, uint16_t& out) {
  if (sec < 0.0f || sec > kCycleSeconds) return false;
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
    if (!toDeciSec(obj["start"].as<float>(), ch.startDs) ||
        !toDeciSec(obj["end"].as<float>(), ch.endDs)) {
      sendError(400, "start and end must be between 0 and 85.5 seconds");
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
  server.on("/api/wifi", HTTP_GET, handleGetWifi);
  server.on("/api/wifi", HTTP_POST, handlePostWifi);
  server.on("/api/wifi/forget", HTTP_POST, handleForgetWifi);
  server.onNotFound(handleNotFound);
  server.begin();
}

void webHandle() { server.handleClient(); }
