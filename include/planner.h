#pragma once
#include <Arduino.h>
String planPathJson(float goalX, float goalY);
bool planAndNavigate(float goalX, float goalY);
