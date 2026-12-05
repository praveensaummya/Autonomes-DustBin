# Autonomous Dustbin Rover Pinout

Pin assignments below are taken from `include/config.h`, `src/motors.cpp`,
`src/lcd_display.cpp`, and `src/imu.cpp`. Confirm the labels on the exact
development board before wiring.

## Controller

- **MCU:** ESP32-S3 (PlatformIO environment: `esp32s3n16r8`)
- **PlatformIO board ID:** `esp32-s3-devkitc-1`
- **Framework:** Arduino
- **Flash configuration:** 16 MB; PSRAM enabled
- **Logic level:** 3.3 V GPIO

## Motor drivers

### L298N — left front and rear motors

| L298N signal | ESP32-S3 GPIO | Firmware role |
|---|---:|---|
| IN1 | 6 | Left motor A direction |
| IN2 | 7 | Left motor A direction |
| IN3 | 9 | Left motor B direction |
| IN4 | 10 | Left motor B direction |
| ENA | 5 | Left motor A PWM |
| ENB | 8 | Left motor B PWM |

### BTS7960B — right front and rear motors

| Driver | RPWM | LPWM | R_EN | L_EN | Firmware role |
|---|---:|---:|---:|---:|---|
| BTS7960 #1 | 11 | 12 | 13 | 14 | Right front motor |
| BTS7960 #2 | 15 | 16 | 17 | 18 | Right rear motor |

Both BTS7960 enable pins are driven HIGH by firmware. Motor PWM is configured
at 30 kHz, 8-bit resolution. Use a separate, correctly rated motor supply and
join its ground to ESP32 ground; do not power the motors from the board's 3.3 V
or 5 V pins.

## Sensors and actuators

| Device | ESP32-S3 GPIO / connection | Notes |
|---|---|---|
| HC-SR04 TRIG | 38 | Output |
| HC-SR04 ECHO | 39 | Input; level-shift the 5 V echo signal to 3.3 V |
| Left IR obstacle sensor | 40 | Digital input; output must be 3.3 V-safe |
| Right IR obstacle sensor | 41 | Digital input; output must be 3.3 V-safe |
| Left wheel encoder | 1 | Rising-edge input, internal pull-up |
| Right wheel encoder | 2 | Rising-edge input, internal pull-up |
| Lid servo signal | 4 | Servo library pulse range: 500–2400 µs |

## I2C bus

The LCD and MPU-6050 share the I2C bus:

| Signal/device | Connection |
|---|---|
| SDA | GPIO 21 |
| SCL | GPIO 22 |
| 16×2 I2C LCD | Address `0x27` |
| MPU-6050 | Address `0x68` |

Check that I2C pull-ups and every module's supply voltage are compatible with
the ESP32-S3's 3.3 V GPIO. Do not connect a 5 V pull-up directly to SDA/SCL.

## Reserved / optional

- Battery ADC monitoring is disabled: `BatteryPin = -1`.
- Wi-Fi uses the ESP32-S3 radio; no GPIO assignment is needed.
- GPIOs not listed here should be treated as unassigned by this firmware.

## Firmware references

- Pin constants and motor/odometry tuning: [`include/config.h`](include/config.h)
- Motor-driver wiring behavior: [`src/motors.cpp`](src/motors.cpp)
- I2C initialization: [`src/lcd_display.cpp`](src/lcd_display.cpp)
- PlatformIO target: [`platformio.ini`](platformio.ini)
