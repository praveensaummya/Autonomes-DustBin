# Autonomous Dustbin Rover - Project Plan

## Concept
A grid-mapped autonomous rover that navigates from its charging point to a user-selected location on a pre-mapped indoor area, using a mounted phone for camera/vision and an ESP32-S3 for low-level control.

## Hardware
- ESP32-S3 N16R8 (control, Wi-Fi, motor PWM)
- L298N (left side: 2 motors)
- 2x BTS7960B (right side: 2 motors) -> 4 independently controllable wheels
- HC-SR04 ultrasonic + 2x IR obstacle sensors (front)
- 2x Hall effect encoders (left/right wheels) for odometry
- MPU-6050 (HW-123) IMU
- Servo lid
- 16x2 I2C LCD
- Live camera preview on controller phone during manual mapping
- Mounted smartphone: camera, GPS/IMU, compute, comms

## Mapping Phase (Human + AI)
1. User drives rover manually around the area.
2. Grid map is built from odometry + phone sensors.
3. Obstacles (furniture) marked by AI vision + human input.
4. Landmarks (furniture color, objects, windows, doors) recorded as visual pins for localization.
5. Full 3D map: floor plan + walls, windows, doors, furniture heights/volumes for navigation and collision avoidance.

## Localization
- Phone camera visual landmarks + IMU/GPS dead-reckoning.
- ESP32-S3 provides wheel odometry + IMU fallback.
- Current pose (x, y, theta) on grid.

## Processing Location
- AI perception, mapping, and path decisions run on the mounted phone.
- ESP32-S3 executes low-level control and safety.

## Navigation
1. User taps target grid cell in phone app.
2. Path planner (A* on grid) computes route avoiding obstacles.
3. Rover follows waypoints; obstacle avoidance overrides on sensor triggers.
4. Returns to charging point when idle / low battery.

## Communication
- Phone app <-> ESP32-S3 over Wi-Fi (existing web API extended).
- Phone streams camera + location to backend/AI for mapping and detection.

## Software Modules (ESP32-S3)
- Motors (4-wheel individual control)
- Sensors (ultrasonic, IR, IMU)
- Lid servo
- LCD status
- Web API (manual, auto, sensors, mode, lid)
- Odometry + pose reporting (new)
- Waypoint follower (new)

## Phone App
- Grid map editor/viewer
- Tap-to-navigate
- Manual drive (joystick)
- Live camera + telemetry
- Mapping mode (record path + landmarks)

## Backend / AI
- Grid map storage
- Obstacle + landmark detection from camera
- Path planning service
- Pose fusion (phone IMU/GPS + rover odometry)

## Phases
1. Hardware + low-level control (done)
2. Odometry + pose reporting
3. Phone app skeleton + Wi-Fi link
4. Mapping mode + grid storage
5. AI landmark/obstacle detection
6. Path planning + autonomous navigation
7. Charging dock + return-to-base
8. Testing & tuning
EOF
echo done