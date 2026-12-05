#include "mapping.h"
#include "odometry.h"
#include <ArduinoJson.h>
#include <LittleFS.h>

static bool mapping = false;
static JsonDocument doc;
static JsonArray pts;

void initMapping() {
  LittleFS.begin(true);
  doc.clear();
  pts = doc["path"].to<JsonArray>();
  mapping = false;
  File f = LittleFS.open("/map.json", "r");
  if (f) {
    deserializeJson(doc, f);
    pts = doc["path"].to<JsonArray>();
    f.close();
  }
}

void startMapping() {
  doc.clear();
  pts = doc["path"].to<JsonArray>();
  resetPose();
  mapping = true;
}

void stopMapping() {
  mapping = false;
  File f = LittleFS.open("/map.json", "w");
  if (f) { serializeJson(doc, f); f.close(); }
}

bool isMapping() { return mapping; }

static unsigned long lastSample = 0;
void updateMapping() {
  if (!mapping) return;
  unsigned long now = millis();
  if (now - lastSample < 500) return;
  lastSample = now;
  Pose p = getPose();
  JsonObject o = pts.add<JsonObject>();
  o["x"] = p.x;
  o["y"] = p.y;
  o["t"] = p.theta;
}

String getMapJson() {
  String out;
  serializeJson(doc, out);
  return out;
}

bool loadMapJson(const String& body) {
  JsonDocument incoming;
  if (deserializeJson(incoming, body) != DeserializationError::Ok) return false;
  doc.clear();
  doc.set(incoming);
  if (!doc["path"].is<JsonArray>()) doc["path"].to<JsonArray>();
  pts = doc["path"].as<JsonArray>();
  return true;
}
