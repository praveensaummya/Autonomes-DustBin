# Communication Architecture

## Devices
- **ESP32-S3** (rover controller): Wi-Fi AP/STA, HTTP server (port 80), WebSocket (port 81), motor/sensor control.
- **Mounted phone** (on rover): camera, GPS, IMU; streams sensor data to ESP32-S3.
- **Controller phone** (user): manual/auto control, telemetry, mapping, navigation.

## Network
- ESP32-S3 creates Wi-Fi AP `ESP32_Dustbin_Rover` (or joins home Wi-Fi).
- Both phones connect to the same network.
- Controller phone <-> ESP32-S3: HTTP REST + WebSocket.
- Mounted phone -> ESP32-S3: HTTP POST sensor data.

## ESP32-S3 HTTP Endpoints (port 80)
- `GET /` : web UI
- `GET /control` : manual control + camera preview page
- `GET /dashboard` : telemetry + map canvas
- `GET /sensors` : JSON (dist, IR, mode, avoidance, imu, encoders)
- `GET /pose` : JSON (x, y, theta, ticks)
- `GET /goto?x=&y=` : start navigation to point
- `GET /waypoint?x=&y=` : add waypoint
- `GET /waypoints-clear` : clear waypoints
- `GET /return-home` : navigate to (0,0)
- `GET /nav-cancel`, `GET /nav-status`
- `GET /mapping-start`, `GET /mapping-stop`, `GET /map`
- `GET /obstacles`, `POST /obstacles` (JSON body with x,y,w,h,d), `GET /obstacle?x=&y=&w=&h=&d=`, `GET /obstacles-clear`
- `POST /phone-data` : receive mounted phone sensor JSON
- `GET /phone-status` : last phone data
- `GET /set-mode?mode=manual|auto`
- `GET /manual-drive?left=&right=` or `?lf=&lr=&rf=&rr=`
- `GET /toggle-avoidance`, `/lid-open`, `/lid-close`
- Movement: `/forward`, `/backward`, `/left`, `/right`, `/stop`

## WebSocket (port 81)
- ESP32-S3 broadcasts JSON telemetry every 500ms:
  - distance, IR, mode, avoidance
  - pose (x, y, theta)
  - nav status (navigating, reached)
- Controller app subscribes for live updates.

## Data Flow
1. Mounted phone reads IMU/GPS/camera.
2. Mounted phone POSTs JSON to `http://<esp32-ip>/phone-data`.
3. ESP32-S3 stores latest phone data; exposed via `/phone-status`.
4. Controller phone sends commands via HTTP endpoints.
5. Controller phone receives telemetry via WebSocket.
6. ESP32-S3 uses sensors/odometry/IMU for obstacle avoidance and navigation.

## Versioned Map Format

Maps uploaded to ESP32-S3 use JSON version `3` with millimetre units:

- `room`: `{width, height}`
- `home`: `{x, y, z}`
- `path`: array of `{x, y, t}`
- `obstacles`: array of `{x, y, w, h, d}`
- `landmarks`: array of `{id, type, x, y, z, w, h, d, confidence}`

Supported landmark types are `door`, `window`, `wall`, `furniture`, and `charging_dock`.

## Mounted Phone -> Controller Phone (optional)
- Mounted phone performs AI perception + mapping and sends high-level commands (/goto, /waypoint, /return-home) to ESP32-S3.
- Mounted phone can stream camera to controller via WebRTC or HTTP MJPEG (future).
- Currently camera preview is local on each phone.

## Notes
- Wi-Fi preferred over Bluetooth for bandwidth/latency.
- All endpoints are unauthenticated (local network only).

## Processing Split
- Mounted phone: camera, GPS, IMU; runs AI (landmarks, obstacles), builds/updates map, decides target waypoints.
- ESP32-S3: low-level motor control, safety (obstacle stop), odometry, waypoint following.
- Controller phone: UI, manual override, map view, monitoring.

## Command Flow (mounted phone)
1. Mounted phone detects landmark/obstacle and updates map.
2. Mounted phone computes next waypoint.
3. Mounted phone calls GET http://<esp32-ip>/waypoint?x=&y= (or /goto).
4. ESP32-S3 follows waypoint; reports pose via WebSocket//pose.
5. Mounted phone adjusts next waypoint based on new pose.
