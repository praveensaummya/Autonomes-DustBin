#include "odometry.h"
#include "config.h"
#include "encoders.h"
#include <math.h>

static Pose pose{0,0,0};
static long prevLeft = 0;
static long prevRight = 0;
static bool initialized = false;

void initOdometry() {
  resetTicks();
  prevLeft = 0;
  prevRight = 0;
  pose = {0,0,0};
  initialized = true;
}

void updateOdometry() {
  if (!initialized) initOdometry();
  long l = getLeftTicks();
  long r = getRightTicks();
  long dl = l - prevLeft;
  long dr = r - prevRight;
  prevLeft = l;
  prevRight = r;

  float circ = PI * Config::WheelDiameterMm;
  float distL = (dl / Config::TicksPerRev) * circ;
  float distR = (dr / Config::TicksPerRev) * circ;
  float dist = (distL + distR) / 2.0f;
  float dtheta = (distR - distL) / Config::WheelBaseMm;

  pose.theta += dtheta;
  pose.x += dist * cosf(pose.theta);
  pose.y += dist * sinf(pose.theta);
}

Pose getPose() { return pose; }
void resetPose() { pose = {0,0,0}; resetTicks(); prevLeft = 0; prevRight = 0; }
