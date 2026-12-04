#include "odometry.h"
#include "config.h"
#include "encoders.h"
#include "imu.h"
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

static float encoderTheta = 0.0f;
static float fusedTheta = 0.0f;
static float gyroBiasZ = 0.0f;
static unsigned long lastImuMs = 0;
static bool imuCalibrated = false;

void calibrateImuBias() {
  float sum = 0; int n = 0;
  for (int i = 0; i < 200; i++) {
    ImuData d = readImu();
    if (d.ok) { sum += d.gz; n++; }
    delay(5);
  }
  if (n > 0) gyroBiasZ = sum / n;
  imuCalibrated = true;
  lastImuMs = millis();
}

void updateOdometry() {
  if (!initialized) initOdometry();
  if (!imuCalibrated) calibrateImuBias();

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
  float dthetaEnc = (distR - distL) / Config::WheelBaseMm;
  encoderTheta += dthetaEnc;

  unsigned long now = millis();
  float dt = (now - lastImuMs) / 1000.0f;
  if (dt <= 0) dt = 0.001f;
  lastImuMs = now;

  ImuData imu = readImu();
  if (imu.ok) {
    float gyroRate = (imu.gz - gyroBiasZ) * (PI / 180.0f); // deg/s -> rad/s
    fusedTheta += gyroRate * dt;
    const float alpha = 0.85f;
    fusedTheta = alpha * fusedTheta + (1.0f - alpha) * encoderTheta;
  } else {
    fusedTheta = encoderTheta;
  }

  pose.theta = fusedTheta;
  pose.x += dist * cosf(pose.theta);
  pose.y += dist * sinf(pose.theta);
}

Pose getPose() { return pose; }
void resetPose() { pose = {0,0,0}; encoderTheta = 0.0f; fusedTheta = 0.0f; resetTicks(); prevLeft = 0; prevRight = 0; }
