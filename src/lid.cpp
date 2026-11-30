#include "lid.h"
#include "config.h"
#include <ESP32Servo.h>

static Servo binServo;

void initLid() {
  ESP32PWM::allocateTimer(0);
  binServo.setPeriodHertz(50);
  binServo.attach(Config::ServoPin, 500, 2400);
  binServo.write(0);
}

void openLid() { binServo.write(90); }
void closeLid() { binServo.write(0); }
