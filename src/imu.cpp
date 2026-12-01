#include "imu.h"
#include "config.h"
#include <Wire.h>

static bool writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(Config::MpuAddress);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

static bool readRegs(uint8_t reg, uint8_t* buf, size_t len) {
  Wire.beginTransmission(Config::MpuAddress);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(Config::MpuAddress, (uint8_t)len) != len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

void initImu() {
  writeReg(0x6B, 0x00); // wake up
  delay(100);
  writeReg(0x1A, 0x03); // DLPF
  writeReg(0x1B, 0x00); // gyro +/-250 dps
  writeReg(0x1C, 0x00); // accel +/-2g
}

ImuData readImu() {
  ImuData d{0,0,0,0,0,0,0,false};
  uint8_t buf[14];
  if (!readRegs(0x3B, buf, 14)) return d;
  int16_t ax = (buf[0]<<8)|buf[1];
  int16_t ay = (buf[2]<<8)|buf[3];
  int16_t az = (buf[4]<<8)|buf[5];
  int16_t temp = (buf[6]<<8)|buf[7];
  int16_t gx = (buf[8]<<8)|buf[9];
  int16_t gy = (buf[10]<<8)|buf[11];
  int16_t gz = (buf[12]<<8)|buf[13];

  d.ax = ax / 16384.0f;
  d.ay = ay / 16384.0f;
  d.az = az / 16384.0f;
  d.gx = gx / 131.0f;
  d.gy = gy / 131.0f;
  d.gz = gz / 131.0f;
  d.temp = temp / 340.0f + 36.53f;
  d.ok = true;
  return d;
}
