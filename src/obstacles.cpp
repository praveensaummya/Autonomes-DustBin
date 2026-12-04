#include "obstacles.h"
#include <LittleFS.h>
#include <ArduinoJson.h>

static JsonDocument doc;

void initObstacles() {
  LittleFS.begin(true);
  doc.clear();
  doc["obs"].to<JsonArray>();
  File f = LittleFS.open("/obstacles.json", "r");
  if (f) { deserializeJson(doc, f); f.close(); }
  if (!doc["obs"].is<JsonArray>()) doc["obs"].to<JsonArray>();
}

void addObstacle(float x, float y, float w, float h, float d) {
  JsonObject o = doc["obs"].add<JsonObject>();
  o["x"] = x; o["y"] = y;
  o["w"] = w; o["h"] = h; o["d"] = d;
  o["r"] = sqrtf(w*w + d*d) / 2.0f;
  File f = LittleFS.open("/obstacles.json", "w");
  if (f) { serializeJson(doc, f); f.close(); }
}

void clearObstacles() {
  doc.clear();
  doc["obs"].to<JsonArray>();
  LittleFS.remove("/obstacles.json");
}

String getObstaclesJson() {
  String out;
  serializeJson(doc, out);
  return out;
}

bool loadObstaclesJson(const String& body) {
  JsonDocument incoming;
  if (deserializeJson(incoming, body) != DeserializationError::Ok) return false;
  doc.clear();
  JsonArray src = incoming["obs"].is<JsonArray>() ? incoming["obs"].as<JsonArray>() : incoming.as<JsonArray>();
  JsonArray dst = doc["obs"].to<JsonArray>();
  for (JsonVariant v : src) {
    JsonObject o = dst.add<JsonObject>();
    o["x"] = v["x"].as<float>();
    o["y"] = v["y"].as<float>();
    o["w"] = v["w"].as<float>();
    o["h"] = v["h"].as<float>();
    o["d"] = v["d"].as<float>();
    o["r"] = v["r"].as<float>();
  }
  File f = LittleFS.open("/obstacles.json", "w");
  if (f) { serializeJson(doc, f); f.close(); }
  return true;
}
