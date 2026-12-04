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
void navigateToDock();
void updateNavigation();
bool isNavigating();
bool isTargetReached();
bool isBlocked();
bool isStuck();
bool isRecovering();
float getTargetX();
float getTargetY();
