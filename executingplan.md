# Executing Plan - Autonomous Dustbin Rover

## Evaluation of Plan

Strengths: clear hardware split, modular ESP32-S3 firmware, web API, IMU/encoders/odometry/navigation/mapping/OTA integrated, controller and mounted Flutter app scaffolds created.
Gaps: no full A* planner, no 3D occupancy map, no AI perception pipeline, no charging dock, no WebRTC camera stream, no robust pose fusion.
Risks: indoor GPS weak; visual localization needs robust features; power/battery; real-time constraints on ESP32-S3; Flutter APK build environment issues (Gradle/memory).

## Current Status (Phase)

**Active phase: M2/M3 transition** (Firmware hardening largely done, phone app MVP scaffolded, mapping mode basics implemented).

### Completed
- [x] ESP32-S3 migration, 4-wheel independent control (L298N + 2x BTS7960B)
- [x] Modular firmware: `motors`, `sensors`, `lid`, `lcd_display`, `web_server`, `state`, `config`, `imu`, `encoders`, `odometry`, `navigation`, `mapping`
- [x] MPU-6050 (HW-123) IMU integration
- [x] Hall-effect encoders (left/right) + odometry pose (`/pose`)
- [x] Waypoint navigation with queue (`/goto`, `/waypoint`, `/waypoints-clear`, `/nav-*`)
- [x] Return home (`/return-home`) and mission save/load (`/mission-save`, `/mission-load`)
- [x] Mapping mode with LittleFS persistence (`/mapping-start`, `/mapping-stop`, `/map`)
- [x] WebSocket telemetry (port 81) + HTTP command API
- [x] Time sync endpoints (`/set-time`, `/time`) + NTP on Wi-Fi connect
- [x] Mounted-phone data ingest (`/phone-data`, `/phone-status`)
- [x] High-frequency control endpoint (`/cmd-vel`)
- [x] ArduinoOTA enabled on ESP32-S3
- [x] Flutter controller app scaffold (`app/`) with camera, WS telemetry, manual controls, mapping, room/home grid, OTA button
- [x] Flutter mounted app scaffold (`mounted_app/`) with IMU/GPS streaming to ESP32-S3, OTA button
- [x] Architecture docs: `plan.md`, `communication.md`

### In Progress / Next
- [ ] Flutter APK builds in current environment (Gradle/toolchain issues)
- [ ] Robust pose fusion (encoders + IMU + phone)
- [x] Obstacle grid storage/endpoints (`/obstacles`, `/obstacle`, `/obstacles-clear`)
- [x] A* path planning on ESP32-S3 (`/plan`, `/navigate`)
- [x] Mounted-phone A* planner + camera/grid/map controls (initial)
- [ ] Mounted-phone AI perception/mapping pipeline
- [ ] WebRTC/MJPEG camera stream to controller
- [ ] 3D map (windows/doors/furniture volumes)
- [ ] Charging dock detection and return-to-dock behavior

## Chosen Stack

### ESP32-S3 Firmware (PlatformIO)
- Framework: Arduino (ESP32 core 3.x)
- Libraries: ESP32Servo, LiquidCrystal_I2C, ArduinoJson, WebSockets (links2004), LittleFS, ArduinoOTA, Preferences, Wire/WiFi/WebServer

### Phone Apps (Flutter)
- `app/` controller: camera, WebSocket telemetry, HTTP commands, mapping controls, grid/home/room input
- `mounted_app/`: sensors_plus, geolocator, camera, HTTP streaming to ESP32-S3
- OTA: `ota_update` package wired to placeholder URLs

### Backend / AI (Planned)
- Python FastAPI, OpenCV, Open3D, NetworkX, YOLO (Ultralytics), SQLite/Postgres, WebSockets

## Roadmap (Milestones)

M1 - Firmware Hardening: **Mostly complete** (odometry, pose, navigation, safety, OTA done; PID tuning pending)
M2 - Phone App MVP: **In progress** (scaffolds exist; build/release pipeline and polish pending)
M3 - Mapping Mode: **In progress** (path recording + persistence done; obstacle storage + A* done; editor pending)
M4 - AI Perception: **Planned**
M5 - 3D Map: **Planned**
M6 - Autonomous Navigation: **Planned** (basic waypoint follower done; A* + recovery pending)
M7 - Charging Dock: **Planned**
M8 - Testing & Polish: **Planned**

## Immediate Next Steps

1. Fix Flutter APK build environment (Gradle/AGP/SDK alignment) and produce debug APKs for both apps.
2. Add obstacle grid editing and A* path planning (mounted phone or backend).
3. Implement WebRTC/MJPEG camera stream from mounted phone to controller.
4. Add pose fusion (encoder+IMU+phone) and watchdog for stale commands.
5. Define map format for 3D landmarks (windows/doors/furniture).