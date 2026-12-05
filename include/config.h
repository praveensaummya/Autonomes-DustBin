#pragma once
#include <Arduino.h>

namespace Config {
constexpr const char* Ssid = "psa1";
constexpr const char* Password = "12345678";
constexpr const char* ApSsid = "ESP32_Dustbin_Rover";
constexpr const char* ApPassword = "password123";

struct L298Pins { int in1, in2, in3, in4, enA, enB; };
constexpr L298Pins L298 = {6, 7, 9, 10, 5, 8};

struct BtsPins { int rpwm, lpwm, ren, len; };
constexpr BtsPins Bts1 = {11, 12, 13, 14};
constexpr BtsPins Bts2 = {15, 16, 17, 18};

constexpr int TrigPin = 38;
constexpr int EchoPin = 39;
constexpr int IrLeftPin = 40;
constexpr int IrRightPin = 41;
constexpr int ServoPin = 4;

constexpr int LcdAddress = 0x27;
constexpr int LcdCols = 16;
constexpr int LcdRows = 2;

constexpr int PwmFreq = 30000;
constexpr int PwmResolution = 8;

constexpr int FixedAutoSpeed = 180;
constexpr float ObstacleDistanceCm = 20.0f;
constexpr float AutoStopDistanceCm = 15.0f;
constexpr unsigned long SensorIntervalMs = 250;
constexpr unsigned long EchoTimeoutUs = 25000;
constexpr float SoundSpeed = 0.0343f;
constexpr int MpuAddress = 0x68;
constexpr int BatteryPin = -1; // set to ADC pin if battery divider connected
constexpr int EncoderLeftPin = 1;
constexpr int EncoderRightPin = 2;
constexpr float WheelDiameterMm = 65.0f;
constexpr float WheelBaseMm = 150.0f;
constexpr float TicksPerRev = 20.0f;
constexpr float PoseGyroWeight = 0.90f;
constexpr float NavTurnKpPwmPerRad = 150.0f;
constexpr float NavTurnInPlaceRad = 0.5f;
constexpr int NavMinSpeed = 70;
constexpr float NavSlowRadiusMm = 100.0f;
}

enum class RoverMode { Manual, Auto };

inline const char* modeToString(RoverMode mode) {
  return mode == RoverMode::Manual ? "manual" : "auto";
}
inline RoverMode modeFromString(const String& value) {
  return value == "auto" ? RoverMode::Auto : RoverMode::Manual;
}

// appended
