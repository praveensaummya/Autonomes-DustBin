#pragma once
#include <Arduino.h>

struct ImuData {
  float ax, ay, az;
  float gx, gy, gz;
  float temp;
  bool ok;
};

void initImu();
ImuData readImu();
