#include "navigation.h"
#include "config.h"
#include "motors.h"
#include "odometry.h"
#include <math.h>
#include <vector>
#include <LittleFS.h>
#include <ArduinoJson.h>

static bool navigating = false;
static bool reached = false;
struct WP { float x, y; };
static std::vector<WP> waypoints;
static size_t wpIndex = 0;
static float targetX = 0, targetY = 0;
static const float GoalRadiusMm = 50.0f;
static const float TurnThresholdRad = 0.3f;

void initNavigation() { navigating = false; reached = false; }

void setTarget(float x, float y) {
  clearWaypoints();
  waypoints.push_back({x, y});
  wpIndex = 0;
  targetX = x; targetY = y;
  navigating = true; reached = false;
  resetPose();
}
void addWaypoint(float x, float y) {
  waypoints.push_back({x, y});
  if (!navigating) { navigating = true; reached = false; wpIndex = 0; targetX = waypoints[0].x; targetY = waypoints[0].y; resetPose(); }
}
void clearWaypoints() {
  waypoints.clear();
  wpIndex = 0;
}
void saveMission() {
  LittleFS.begin(true);
  JsonDocument doc;
  JsonArray arr = doc["wps"].to<JsonArray>();
  for (auto &w : waypoints) { JsonObject o = arr.add<JsonObject>(); o["x"]=w.x; o["y"]=w.y; }
  File f = LittleFS.open("/mission.json", "w");
  if (f) { serializeJson(doc, f); f.close(); }
}
void loadMission() {
  LittleFS.begin(true);
  File f = LittleFS.open("/mission.json", "r");
  if (!f) return;
  JsonDocument doc;
  if (deserializeJson(doc, f) == DeserializationError::Ok) {
    clearWaypoints();
    for (JsonObject o : doc["wps"].as<JsonArray>()) {
      waypoints.push_back({o["x"].as<float>(), o["y"].as<float>()});
    }
    if (!waypoints.empty()) { navigating=true; reached=false; wpIndex=0; targetX=waypoints[0].x; targetY=waypoints[0].y; resetPose(); }
  }
  f.close();
}

void cancelNavigation() {
  navigating = false; reached = false;
  stopAllMotors();
}

void updateNavigation() {
  if (!navigating || reached) return;
  Pose p = getPose();
  float dx = targetX - p.x;
  float dy = targetY - p.y;
  float dist = sqrtf(dx*dx + dy*dy);
  if (dist < GoalRadiusMm) {
    wpIndex++;
    if (wpIndex < waypoints.size()) {
      targetX = waypoints[wpIndex].x;
      targetY = waypoints[wpIndex].y;
      return;
    }
    reached = true;
    navigating = false;
    stopAllMotors();
    return;
  }
  float desired = atan2f(dy, dx);
  float err = desired - p.theta;
  while (err > PI) err -= 2*PI;
  while (err < -PI) err += 2*PI;

  if (fabsf(err) > TurnThresholdRad) {
    if (err > 0) { setLeftSide(-Config::FixedAutoSpeed); setRightSide(Config::FixedAutoSpeed); }
    else { setLeftSide(Config::FixedAutoSpeed); setRightSide(-Config::FixedAutoSpeed); }
  } else {
    setLeftSide(Config::FixedAutoSpeed);
    setRightSide(Config::FixedAutoSpeed);
  }
}

bool isNavigating() { return navigating; }
bool isTargetReached() { return reached; }
