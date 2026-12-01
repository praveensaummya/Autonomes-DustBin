#include "mapping.h"
#include "odometry.h"
#include <ArduinoJson.h>

static bool mapping = false;
static JsonDocument doc;
static JsonArray pts;

void initMapping() {
  doc.clear();
  pts = doc["path"].to<JsonArray>();
  mapping = false;
}

void startMapping() {
  doc.clear();
  pts = doc["path"].to<JsonArray>();
  resetPose();
  mapping = true;
}

void stopMapping() { mapping = false; }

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
