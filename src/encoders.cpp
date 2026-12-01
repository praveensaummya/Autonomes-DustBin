#include "encoders.h"
#include "config.h"

static volatile long leftTicks = 0;
static volatile long rightTicks = 0;

static void IRAM_ATTR onLeft() { leftTicks++; }
static void IRAM_ATTR onRight() { rightTicks++; }

void initEncoders() {
  pinMode(Config::EncoderLeftPin, INPUT_PULLUP);
  pinMode(Config::EncoderRightPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Config::EncoderLeftPin), onLeft, RISING);
  attachInterrupt(digitalPinToInterrupt(Config::EncoderRightPin), onRight, RISING);
}

long getLeftTicks() { return leftTicks; }
long getRightTicks() { return rightTicks; }
void resetTicks() { leftTicks = 0; rightTicks = 0; }
