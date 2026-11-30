#include "sensors.h"
#include "config.h"

void initSensors() {
  pinMode(Config::TrigPin, OUTPUT);
  pinMode(Config::EchoPin, INPUT);
  digitalWrite(Config::TrigPin, LOW);
  pinMode(Config::IrLeftPin, INPUT);
  pinMode(Config::IrRightPin, INPUT);
}

float readDistanceCm() {
  digitalWrite(Config::TrigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(Config::TrigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(Config::TrigPin, LOW);

  unsigned long echoUs = pulseIn(Config::EchoPin, HIGH, Config::EchoTimeoutUs);
  if (echoUs == 0) return -1.0f;
  return (echoUs * Config::SoundSpeed) / 2.0f;
}

int readIrLeft() { return digitalRead(Config::IrLeftPin); }
int readIrRight() { return digitalRead(Config::IrRightPin); }
