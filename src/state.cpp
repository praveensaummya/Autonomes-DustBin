#include "state.h"
RoverMode roverMode = RoverMode::Manual;
bool obstacleAvoidanceEnabled = true;
bool isHomeConnected = false;
unsigned long lastSensorCheck = 0;
