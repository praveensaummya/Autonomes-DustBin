#pragma once
#include <Arduino.h>
struct Pose { float x, y, theta; };
void initOdometry();
void updateOdometry();
Pose getPose();
void resetPose();
void calibrateImuBias();
