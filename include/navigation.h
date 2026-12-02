#pragma once
#include <Arduino.h>
#include "odometry.h"
void initNavigation();
void setTarget(float x, float y);
void addWaypoint(float x, float y);
void clearWaypoints();
void saveMission();
void loadMission();
void cancelNavigation();
void updateNavigation();
bool isNavigating();
bool isTargetReached();
