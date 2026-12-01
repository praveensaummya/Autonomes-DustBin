#pragma once
#include <Arduino.h>
#include "odometry.h"
void initNavigation();
void setTarget(float x, float y);
void cancelNavigation();
void updateNavigation();
bool isNavigating();
bool isTargetReached();
