#pragma once
#include <Arduino.h>

enum class Wheel { LeftFront, LeftRear, RightFront, RightRear };

void initMotors();
void stopAllMotors();
void setWheel(Wheel wheel, int speed);
void setAllWheels(int leftFront, int leftRear, int rightFront, int rightRear);
void setLeftSide(int speed);
void setRightSide(int speed);
int getLastLeftSpeed();
int getLastRightSpeed();
