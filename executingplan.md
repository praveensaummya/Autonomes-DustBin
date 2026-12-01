# Executing Plan - Autonomous Dustbin Rover

## Evaluation of Plan

Strengths: clear hardware split, modular ESP32-S3 firmware already split, web API exists, IMU/motors/sensors integrated.
Gaps: no odometry/pose, no path planning, no 3D map storage, no phone app, no AI pipeline, no charging dock.
Risks: indoor GPS weak; visual localization needs robust features; power/battery; real-time constraints on ESP32-S3.

## Chosen Stack

### ESP32-S3 Firmware (PlatformIO)

- Framework: Arduino (ESP32 core 3.x) - already
- Libraries:
  - ESP32Servo (servo lid)
  - LiquidCrystal_I2C (LCD)
  - MPU6050 raw I2C (current) or Adafruit MPU6050 (optional)
  - ArduinoJson (JSON parsing/building) - add
  - ESPAsyncWebServer + AsyncTCP (non-blocking web + WebSocket) - optional upgrade
  - Preferences (NVS storage) - built-in
- Add: odometry module, waypoint follower, pose reporter

### Landmarks (furniture color, objects) recorded as visual pins for localization.Phone App

- Flutter (cross-platform) OR React Native
- Packages:
  - camera, sensors_plus, geolocator
  - http/websocket_channel
  - flutter_map / google_maps (grid overlay)
  - tflite_flutter (on-device vision, optional)

### Backend / AI

- Python FastAPI
- Libraries:
  - numpy, opencv-python, open3d (3D map)
  - networkx (A* path planning)
  - ultralytics (YOLO object detection)
  - sqlite/PostgreSQL (map storage)
  - websockets

### Mapping / 3D

- Grid resolution: 10 cm cells
- Store: occupancy grid + 3D obstacle boxes + landmark descriptors (ORB/SIFT)
- Coordinate frame: rover-centric, origin at charging dock

## Roadmap (Milestones)

M1 - Firmware Hardening (1-2 weeks)

- Add odometry (wheel ticks + IMU fusion)
- Pose reporting endpoint (/pose)
- Waypoint follower with PID
- Obstacle avoidance integration in auto nav
- Add ArduinoJson; refactor web to JSON

M2 - Phone App MVP (2-3 weeks)

- Manual drive UI + live telemetry
- Map viewer (grid)
- Wi-Fi link to ESP32-S3

M3 - Mapping Mode (2 weeks)

- Record driving path + build grid
- Mark obstacles manually
- Save/load maps

M4 - AI Perception (3 weeks)

- Camera landmark detection (color/objects)
- Window/door detection
- Auto obstacle marking

M5 - 3D Map (2 weeks)

- Add height/volume to obstacles
- Collision envelope for rover

M6 - Autonomous Navigation (3 weeks)

- A* path planning
- Waypoint following with recovery
- Return-to-base

M7 - Charging Dock (1-2 weeks)

- Dock detection (IR/visual)
- Auto charge + status

M8 - Testing & Polish (2 weeks)

- Field tests, tuning, safety

## Immediate Next Steps

1. Add ArduinoJson to platformio.ini
2. Implement odometry + /pose endpoint
3. Add waypoint follower skeleton
4. Create phone app repo and basic manual drive

## Files to Add

- src/odometry.h/cpp
- src/navigation.h/cpp
- include/pose.h
- phone/ (separate repo)
- backend/ (FastAPI)
  EOF
  echo done
