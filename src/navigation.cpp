#include "navigation.h"
#include "config.h"
#include "motors.h"
#include "odometry.h"
#include <math.h>

static bool navigating = false;
static bool reached = false;
static float targetX = 0, targetY = 0;
static const float GoalRadiusMm = 50.0f;
static const float TurnThresholdRad = 0.3f;

void initNavigation() { navigating = false; reached = false; }

void setTarget(float x, float y) {
  targetX = x; targetY = y;
  navigating = true; reached = false;
  resetPose();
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
