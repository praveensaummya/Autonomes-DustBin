#pragma once
#include <Arduino.h>
void initObstacles();
void addObstacle(float x, float y, float w=200, float h=200, float d=200);
void clearObstacles();
String getObstaclesJson();
bool loadObstaclesJson(const String& body);
