#pragma once
#include <Arduino.h>
#include "odometry.h"
void initMapping();
void startMapping();
void stopMapping();
bool isMapping();
void updateMapping();
String getMapJson();
bool loadMapJson(const String& body);
