#pragma once
#include <Arduino.h>
void initObstacles();
void addObstacle(float x, float y);
void clearObstacles();
String getObstaclesJson();
bool loadObstaclesJson(const String& body);
