

# ESP32 Autonomous Dustbin Rover - Pinout Guide

## Project Overview

- **Board**: ESP32 Dev Module
- **Framework**: Arduino
- **Purpose**: Autonomous waste bin with obstacle avoidance, IR sensors, servo lid control, and web interface

## Power Pins

| Pin            | Function      | Notes                    |
| -------------- | ------------- | ------------------------ |
| **3.3V** | Power output  | 3.3V supply for sensors  |
| **5V**   | Power output  | External component power |
| **GND**  | Ground        | Common ground            |
| **VIN**  | Input voltage | 7-12V recommended        |

## Motor Control Pins

| Pin           | GPIO    | Function        |
| ------------- | ------- | --------------- |
| **ENA** | GPIO 32 | PWM Left Motor  |
| **IN1** | GPIO 26 | Motor Direction |
| **IN2** | GPIO 27 | Motor Direction |
| **IN3** | GPIO 14 | Motor Direction |
| **IN4** | GPIO 12 | Motor Direction |
| **ENB** | GPIO 33 | PWM Right Motor |

**PWM Config**: Channel A (GPIO 32), Channel B (GPIO 33), 30kHz, 8-bit resolution

## Sensor Pins

| Pin                  | GPIO    | Component          |
| -------------------- | ------- | ------------------ |
| **trigPin**    | GPIO 5  | HC-SR04 Ultrasonic |
| **echoPin**    | GPIO 18 | HC-SR04 Ultrasonic |
| **irLeftPin**  | GPIO 34 | IR Obstacle Sensor |
| **irRightPin** | GPIO 35 | IR Obstacle Sensor |

## Servo/Lid Control

- **servoPin**: GPIO 4
- **PWM**: 50 Hz, 500-2400 μs pulse width
- **Positions**: 0° = closed, 90° = open

## LCD Display (I2C)

- **SDA**: GPIO 21
- **SCL**: GPIO 22
- **Address**: 0x27, 16x2 characters

## WiFi Connectivity

- **SSID**: `Chandana_Fiber`
- **Password**: `#praveen0000`
- **AP Mode**: `ESP32_Dustbin_Rover` / `password123`

## Custom LCD Characters

- **wifiIcon**: WiFi connected home
- **apIcon**: Access Point mode
- **manualIcon**: Manual mode
- **autoIcon**: Auto mode

## Built-in LED

- **GPIO 2**: Onboard ESP32 LED

## Quick PDF Creation Instructions

### Method 1: Markdown Editor

1. Copy the content above
2. Paste into: Typora, Mark Text, VS Code, Obsidian
3. Export → Save as PDF

### Method 2: Online Converter

1. Save as `pinout.md`
2. Go to: markdown2pdf.com, rarnik.com/markdown-pdf, similar
3. Upload and download PDF

### Method 3: Command Line

```bash
pandoc pinout.md -o pinout.pdf
```

### Method 4: Word/Docs

1. Paste into Microsoft Word or Google Docs
2. Format as needed
3. File → Download → PDF

### Method 5: PlatformIO IDE

Since this is a PlatformIO project, you can also:

1. Open in VS Code with PlatformIO extension
2. Use the built-in markdown preview
3. Export from there

---

## Complete Pin Reference Table

| Component       | GPIO Pins                     | Library/Function                                      |
| --------------- | ----------------------------- | ----------------------------------------------------- |
| Left Motor PWM  | GPIO 32                       | `ledcWrite(pwmChannelA, speed)`                     |
| Right Motor PWM | GPIO 33                       | `ledcWrite(pwmChannelB, speed)`                     |
| Left Motor Dir  | GPIO 26, 27                   | `digitalWrite(IN1/HIGH`, `digitalWrite(IN2, LOW)` |
| Right Motor Dir | GPIO 14, 12                   | `digitalWrite(IN3/HIGH`, `digitalWrite(IN4, LOW)` |
| Distance Sensor | GPIO 5 (trig), GPIO 18 (echo) | `pulseIn(echoPin, HIGH)`                            |
| IR Left         | GPIO 34                       | `digitalRead(irLeftPin)`                            |
| IR Right        | GPIO 35                       | `digitalRead(irRightPin)`                           |
| Servo           | GPIO 4                        | `binServo.write(angle)`                             |
| LCD SDA         | GPIO 21                       | `lcd.init()`, `lcd.setCursor()`                   |
| LCD SCL         | GPIO 22                       | `lcd.print()`, `lcd.createChar()`                 |
| WiFi            | Built-in                      | `WiFi.begin()`, `WebServer`                       |
| Preferences     | Internal                      | `preferences.begin()`, `preferences.getString()`  |

---

## Wiring Priority Order

1. **Power**: Connect GND, 5V/VIN
2. **Motors**: ENA(32), IN1(26), IN2(27), IN3(14), IN4(12), ENB(33)
3. **Sensors**: trig(5), echo(18), irLeft(34), irRight(35)
4. **Servo**: GPIO 4
5. **LCD**: SDA(21), SCL(22)
6. **Verify**: Upload test code, check all functions

---

## Project Metadata

- **Project**: Autonomes DustBin
- **Board**: ESP32 Dev Module (`esp32dev`)
- **Framework**: Arduino
- **Libraries**: ESP32Servo, LiquidCrystal_I2C, WiFi, WebServer, Preferences
- **Configuration**: `platformio.ini` - `platform = espressif32`, `board = esp32dev`
- **Created**: November 2024
- **Author**: rouger

---

You now have all the pinout information needed to create a professional PDF. The content is organized in tables and diagrams that translate well to PDF format. Simply copy into your preferred editor and export!
