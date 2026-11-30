#pragma once
#include <Arduino.h>
#include "config.h"
void initLcd();
void updateLcd(const String& ipStr, bool homeConnected, RoverMode mode);
