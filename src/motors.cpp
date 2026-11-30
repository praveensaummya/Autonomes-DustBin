#include "motors.h"
#include "config.h"

namespace Pwm {
constexpr int L298A = 0;
constexpr int L298B = 1;
constexpr int Bts1R = 2;
constexpr int Bts1L = 3;
constexpr int Bts2R = 4;
constexpr int Bts2L = 5;
}

static int lastLeftSpeed = 0;
static int lastRightSpeed = 0;

void initMotors() {
  pinMode(Config::L298.in1, OUTPUT); pinMode(Config::L298.in2, OUTPUT);
  pinMode(Config::L298.in3, OUTPUT); pinMode(Config::L298.in4, OUTPUT);

  pinMode(Config::Bts1.ren, OUTPUT); pinMode(Config::Bts1.len, OUTPUT);
  pinMode(Config::Bts2.ren, OUTPUT); pinMode(Config::Bts2.len, OUTPUT);
  digitalWrite(Config::Bts1.ren, HIGH); digitalWrite(Config::Bts1.len, HIGH);
  digitalWrite(Config::Bts2.ren, HIGH); digitalWrite(Config::Bts2.len, HIGH);

  ledcSetup(Pwm::L298A, Config::PwmFreq, Config::PwmResolution);
  ledcSetup(Pwm::L298B, Config::PwmFreq, Config::PwmResolution);
  ledcSetup(Pwm::Bts1R, Config::PwmFreq, Config::PwmResolution);
  ledcSetup(Pwm::Bts1L, Config::PwmFreq, Config::PwmResolution);
  ledcSetup(Pwm::Bts2R, Config::PwmFreq, Config::PwmResolution);
  ledcSetup(Pwm::Bts2L, Config::PwmFreq, Config::PwmResolution);

  ledcAttachPin(Config::L298.enA, Pwm::L298A);
  ledcAttachPin(Config::L298.enB, Pwm::L298B);
  ledcAttachPin(Config::Bts1.rpwm, Pwm::Bts1R);
  ledcAttachPin(Config::Bts1.lpwm, Pwm::Bts1L);
  ledcAttachPin(Config::Bts2.rpwm, Pwm::Bts2R);
  ledcAttachPin(Config::Bts2.lpwm, Pwm::Bts2L);
}

void stopAllMotors() {
  lastLeftSpeed = 0;
  lastRightSpeed = 0;
  digitalWrite(Config::L298.in1, LOW); digitalWrite(Config::L298.in2, LOW);
  digitalWrite(Config::L298.in3, LOW); digitalWrite(Config::L298.in4, LOW);
  ledcWrite(Pwm::L298A, 0);
  ledcWrite(Pwm::L298B, 0);
  ledcWrite(Pwm::Bts1R, 0); ledcWrite(Pwm::Bts1L, 0);
  ledcWrite(Pwm::Bts2R, 0); ledcWrite(Pwm::Bts2L, 0);
}

static void setL298MotorA(int speed) {
  if (speed > 0) { digitalWrite(Config::L298.in1, HIGH); digitalWrite(Config::L298.in2, LOW); ledcWrite(Pwm::L298A, speed); }
  else if (speed < 0) { digitalWrite(Config::L298.in1, LOW); digitalWrite(Config::L298.in2, HIGH); ledcWrite(Pwm::L298A, -speed); }
  else { digitalWrite(Config::L298.in1, LOW); digitalWrite(Config::L298.in2, LOW); ledcWrite(Pwm::L298A, 0); }
}

static void setL298MotorB(int speed) {
  if (speed > 0) { digitalWrite(Config::L298.in3, HIGH); digitalWrite(Config::L298.in4, LOW); ledcWrite(Pwm::L298B, speed); }
  else if (speed < 0) { digitalWrite(Config::L298.in3, LOW); digitalWrite(Config::L298.in4, HIGH); ledcWrite(Pwm::L298B, -speed); }
  else { digitalWrite(Config::L298.in3, LOW); digitalWrite(Config::L298.in4, LOW); ledcWrite(Pwm::L298B, 0); }
}

static void setBts1(int speed) {
  if (speed > 0) { ledcWrite(Pwm::Bts1R, speed); ledcWrite(Pwm::Bts1L, 0); }
  else if (speed < 0) { ledcWrite(Pwm::Bts1R, 0); ledcWrite(Pwm::Bts1L, -speed); }
  else { ledcWrite(Pwm::Bts1R, 0); ledcWrite(Pwm::Bts1L, 0); }
}

static void setBts2(int speed) {
  if (speed > 0) { ledcWrite(Pwm::Bts2R, speed); ledcWrite(Pwm::Bts2L, 0); }
  else if (speed < 0) { ledcWrite(Pwm::Bts2R, 0); ledcWrite(Pwm::Bts2L, -speed); }
  else { ledcWrite(Pwm::Bts2R, 0); ledcWrite(Pwm::Bts2L, 0); }
}

void setWheel(Wheel wheel, int speed) {
  if (wheel == Wheel::LeftFront || wheel == Wheel::LeftRear) lastLeftSpeed = speed;
  else lastRightSpeed = speed;
  switch (wheel) {
    case Wheel::LeftFront: setL298MotorA(speed); break;
    case Wheel::LeftRear: setL298MotorB(speed); break;
    case Wheel::RightFront: setBts1(speed); break;
    case Wheel::RightRear: setBts2(speed); break;
  }
}

void setAllWheels(int leftFront, int leftRear, int rightFront, int rightRear) {
  lastLeftSpeed = leftFront;
  lastRightSpeed = rightFront;
  setL298MotorA(leftFront);
  setL298MotorB(leftRear);
  setBts1(rightFront);
  setBts2(rightRear);
}

void setLeftSide(int speed) {
  setL298MotorA(speed);
  setL298MotorB(speed);
}

void setRightSide(int speed) {
  setBts1(speed);
  setBts2(speed);
}

// backward compat alias
void stopMotors() { stopAllMotors(); }

int getLastLeftSpeed() { return lastLeftSpeed; }
int getLastRightSpeed() { return lastRightSpeed; }
