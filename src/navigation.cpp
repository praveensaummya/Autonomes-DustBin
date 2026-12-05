#include "navigation.h"
#include "config.h"
#include "motors.h"
#include "odometry.h"
#include "sensors.h"
#include "state.h"
#include <math.h>
#include <vector>
#include <LittleFS.h>
#include <ArduinoJson.h>

static bool navigating = false;
static bool blocked = false;
static bool stuck = false;
static bool recovering = false;
static unsigned long recoveryStart = 0;
static float lastWdist = -1.0f;
static unsigned long lastProgressMs = 0;
static bool reached = false;
struct WP { float x, y; };
static std::vector<WP> waypoints;
static size_t wpIndex = 0;
static float targetX = 0, targetY = 0;
static const float GoalRadiusMm = 50.0f;

void initNavigation() { navigating = false; reached = false; }

void setTarget(float x, float y) {
  clearWaypoints();
  waypoints.push_back({x, y});
  wpIndex = 0;
  targetX = x; targetY = y;
  navigating = true; reached = false; stuck = false; blocked = false; recovering = false;
  lastWdist = -1.0f; lastProgressMs = millis();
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

void navigateToDock() { setTarget(dockX, dockY); }
void cancelNavigation() {
  navigating = false; reached = false; blocked = false; stuck = false; recovering = false;
  lastWdist = -1.0f;
  stopAllMotors();
}

void updateNavigation() {
  if (!navigating || reached) return;
  float dist = readDistanceCm();
  int irL = readIrLeft();
  int irR = readIrRight();
  if (obstacleAvoidanceEnabled && ((dist > 0 && dist < Config::AutoStopDistanceCm) || irL == 0 || irR == 0)) {
    blocked = true;
    if (!recovering) {
      recovering = true;
      recoveryStart = millis();
    }
    unsigned long elapsed = millis() - recoveryStart;
    if (elapsed < 500) {
      setLeftSide(-Config::FixedAutoSpeed);
      setRightSide(-Config::FixedAutoSpeed);
    } else if (elapsed < 1000) {
      setLeftSide(Config::FixedAutoSpeed);
      setRightSide(-Config::FixedAutoSpeed);
    } else {
      recovering = false;
      blocked = false;
      lastWdist = -1.0f;
      lastProgressMs = millis();
    }
    return;
  }
  blocked = false;
  recovering = false;
  Pose p = getPose();
  float dx = targetX - p.x;
  float dy = targetY - p.y;
  float wdist = sqrtf(dx*dx + dy*dy);
  if (lastWdist < 0 || wdist < lastWdist - 5.0f) {
    lastWdist = wdist;
    lastProgressMs = millis();
  } else if (millis() - lastProgressMs > 8000) {
    stuck = true;
    navigating = false;
    stopAllMotors();
    lastWdist = -1.0f;
    return;
  }
  if (wdist < GoalRadiusMm) {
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

  float correction = Config::NavTurnKpPwmPerRad * err;
  if (fabsf(err) > Config::NavTurnInPlaceRad) {
    float turn = fminf((float)Config::FixedAutoSpeed, fabsf(correction));
    int direction = err > 0 ? 1 : -1;
    setLeftSide((int)lroundf(-direction * turn));
    setRightSide((int)lroundf(direction * turn));
  } else {
    float speedScale = fminf(1.0f, wdist / Config::NavSlowRadiusMm);
    float baseSpeed = Config::NavMinSpeed +
                      (Config::FixedAutoSpeed - Config::NavMinSpeed) * speedScale;
    float leftSpeed = fmaxf(-Config::FixedAutoSpeed,
                            fminf(Config::FixedAutoSpeed, baseSpeed - correction));
    float rightSpeed = fmaxf(-Config::FixedAutoSpeed,
                             fminf(Config::FixedAutoSpeed, baseSpeed + correction));
    setLeftSide((int)lroundf(leftSpeed));
    setRightSide((int)lroundf(rightSpeed));
  }
}

bool isNavigating() { return navigating; }
bool isBlocked() { return blocked; }
bool isStuck() { return stuck; }
bool isRecovering() { return recovering; }
float getTargetX() { return targetX; }
float getTargetY() { return targetY; }
bool isTargetReached() { return reached; }
