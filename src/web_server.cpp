#include "web_server.h"
#include "config.h"
#include "state.h"
#include "motors.h"
#include "sensors.h"
#include "lid.h"
#include "lcd_display.h"
#include "imu.h"
#include "encoders.h"
#include "odometry.h"
#include "navigation.h"
#include "mapping.h"
#include "obstacles.h"
#include "planner.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <sys/time.h>
#include <WebSocketsServer.h>

static WebServer server(80);
static WebSocketsServer webSocket(81);
static unsigned long lastWsBroadcast = 0;
static String lastPhoneData = "{}";
static unsigned long lastCmdTime = 0;
static bool cmdVelActive = false;
static Preferences preferences;

static void handleSetMode() {
  if (server.hasArg("mode")) {
    roverMode = modeFromString(server.arg("mode"));
    preferences.putString("roverMode", modeToString(roverMode));
    Serial.println("Mode changed to: " + String(modeToString(roverMode)));
    stopAllMotors();
    updateLcd(isHomeConnected ? WiFi.localIP().toString() : WiFi.softAPIP().toString(), isHomeConnected, roverMode);
    server.send(200, "text/plain", "Mode set to " + String(modeToString(roverMode)));
  } else {
    server.send(400, "text/plain", "Missing mode parameter");
  }
}

static void handleManualDrive() {
  if (roverMode != RoverMode::Manual) {
    server.send(400, "text/plain", "Ignored: Not in manual mode");
    return;
  }
  if (server.hasArg("lf") && server.hasArg("lr") && server.hasArg("rf") && server.hasArg("rr")) {
    setAllWheels(server.arg("lf").toInt(), server.arg("lr").toInt(), server.arg("rf").toInt(), server.arg("rr").toInt());
    server.send(200, "text/plain", "OK");
    return;
  }
  if (server.hasArg("left") && server.hasArg("right")) {
    setLeftSide(server.arg("left").toInt());
    setRightSide(server.arg("right").toInt());
    server.send(200, "text/plain", "OK");
    return;
  }
  server.send(400, "text/plain", "Missing speed parameters");
}

static void handleSensors() {
  float distance = readDistanceCm();
  int irLeft = readIrLeft();
  int irRight = readIrRight();

  String json = "{";
  json += "\"dist\":" + (distance < 0 ? "\"Out of range\"" : String(distance, 1)) + ",";
  json += "\"irLeft\":" + String(irLeft) + ",";
  json += "\"irRight\":" + String(irRight) + ",";
  json += "\"mode\":\"" + String(modeToString(roverMode)) + "\",";
  json += "\"avoidance\":" + String(obstacleAvoidanceEnabled ? "true" : "false");
  ImuData imu = readImu();
  json += ",\"imu\":{" + String("\"ok\":") + String(imu.ok ? "true" : "false") +
          ",\"ax\":" + String(imu.ax, 3) + ",\"ay\":" + String(imu.ay, 3) + ",\"az\":" + String(imu.az, 3) +
          ",\"gx\":" + String(imu.gx, 3) + ",\"gy\":" + String(imu.gy, 3) + ",\"gz\":" + String(imu.gz, 3) +
          ",\"temp\":" + String(imu.temp, 2) + "}";
  json += ",\"enc\":{" + String("\"left\":") + String(getLeftTicks()) + ",\"right\":" + String(getRightTicks()) + "}";
  json += "}";
  server.send(200, "application/json", json);
}

static void handleToggleAvoidance() {
  obstacleAvoidanceEnabled = !obstacleAvoidanceEnabled;
  preferences.putBool("avoidance", obstacleAvoidanceEnabled);
  Serial.printf("Obstacle Avoidance toggled to: %s\n", obstacleAvoidanceEnabled ? "ENABLED" : "DISABLED");
  String json = "{\"avoidance\":" + String(obstacleAvoidanceEnabled ? "true" : "false") + "}";
  server.send(200, "application/json", json);
}

static void handleLidOpen() { openLid(); server.send(200, "text/plain", "Lid Opened"); }
static void handleLidClose() { closeLid(); server.send(200, "text/plain", "Lid Closed"); }

static void handleForward() {
  float dist = readDistanceCm();
  int irL = readIrLeft();
  int irR = readIrRight();

  if (obstacleAvoidanceEnabled && ((dist > 0 && dist < Config::ObstacleDistanceCm) || irL == 0 || irR == 0)) {
    stopAllMotors();
    server.send(200, "text/plain", "Blocked: Obstacle Ahead!");
    return;
  }
  setLeftSide(Config::FixedAutoSpeed);
  setRightSide(Config::FixedAutoSpeed);
  server.send(200, "text/plain", "Moving Forward");
}

static void handleBackward() {
  setLeftSide(-Config::FixedAutoSpeed);
  setRightSide(-Config::FixedAutoSpeed);
  server.send(200, "text/plain", "Moving Backward");
}

static void handleLeft() {
  setLeftSide(-Config::FixedAutoSpeed);
  setRightSide(Config::FixedAutoSpeed);
  server.send(200, "text/plain", "Turning Left");
}

static void handleRight() {
  setLeftSide(Config::FixedAutoSpeed);
  setRightSide(-Config::FixedAutoSpeed);
  server.send(200, "text/plain", "Turning Right");
}

static void handleStop() {
  stopAllMotors();
  cmdVelActive = false;
  server.send(200, "text/plain", "Stopped");
}

static void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
  html += "<style>";
  html += "body { text-align: center; font-family: sans-serif; background: #222; color: #fff; margin-top: 20px;}";
  html += "button { background: #008CBA; border: none; color: white; padding: 15px 30px; font-size: 18px; margin: 8px; border-radius: 10px; cursor: pointer;}";
  html += "button:active { background: #005f73; }";
  html += ".stop { background: #d90429; }";
  html += ".lid-open { background: #7209b7; }";
  html += ".lid-close { background: #b5179e; }";
  html += ".card { background: #1e1e1e; padding: 12px; margin: 10px auto; width: 85%; border-radius: 8px; border: 1px solid #444; }";
  html += "#dist { color: #00f5d4; font-size: 18px; }";
  html += ".ir-active { color: #ff4d4d; font-weight: bold; }";
  html += ".ir-clear { color: #2ecc71; }";
  html += ".switch-container { font-size: 16px; margin: 10px; }";
  html += "input[type=checkbox] { width: 22px; height: 22px; vertical-align: middle; cursor: pointer; }";
  html += "</style></head><body>";
  html += "<h1>ESP32 Dustbin Rover</h1>";
  html += "<div class=\"card\">";
  html += "<div class=\"switch-container\">";
  html += "<label>Auto-Stop / Avoidance: <input type=\"checkbox\" id=\"avoidanceToggle\" " + String(obstacleAvoidanceEnabled ? "checked" : "") + " onclick=\"toggleAvoidance()\"></label>";
  html += "</div><hr style=\"border-color: #444;\">";
  html += "<div id=\"dist\">Distance: Measuring...</div>";
  html += "<div id=\"ir-left\">Left IR: Checking...</div>";
  html += "<div id=\"ir-right\">Right IR: Checking...</div>";
  html += "</div>";
  html += "<p><button class=\"lid-open\" onclick=\"fetch('/lid-open')\">OPEN LID</button>";
  html += "<button class=\"lid-close\" onclick=\"fetch('/lid-close')\">CLOSE LID</button></p>";
  html += "<p><button onclick=\"fetch('/forward')\">FORWARD</button></p>";
  html += "<p><button onclick=\"fetch('/left')\">LEFT</button>";
  html += "<button class=\"stop\" onclick=\"fetch('/stop')\">STOP</button>";
  html += "<button onclick=\"fetch('/right')\">RIGHT</button></p>";
  html += "<p><button onclick=\"fetch('/backward')\">BACKWARD</button></p>";
  html += "<script>";
  html += "async function toggleAvoidance() {";
  html += "  let res = await fetch('/toggle-avoidance');";
  html += "  let data = await res.json();";
  html += "  document.getElementById('avoidanceToggle').checked = data.avoidance;";
  html += "}";
  html += "setInterval(async () => {";
  html += "  let res = await fetch('/sensors');";
  html += "  let data = await res.json();";
  html += "  document.getElementById('dist').innerText = 'Distance: ' + data.dist + ' cm';";
  html += "  let lElem = document.getElementById('ir-left');";
  html += "  lElem.innerText = 'Left IR: ' + (data.irLeft == 0 ? 'OBSTACLE DETECTED' : 'Clear');";
  html += "  lElem.className = data.irLeft == 0 ? 'ir-active' : 'ir-clear';";
  html += "  let rElem = document.getElementById('ir-right');";
  html += "  rElem.innerText = 'Right IR: ' + (data.irRight == 0 ? 'OBSTACLE DETECTED' : 'Clear');";
  html += "  rElem.className = data.irRight == 0 ? 'ir-active' : 'ir-clear';";
  html += "}, 400);";
  html += "</script>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

static void handlePose() {
  Pose p = getPose();
  String json = "{";
  json += "\"x\":" + String(p.x, 2) + ",";
  json += "\"y\":" + String(p.y, 2) + ",";
  json += "\"theta\":" + String(p.theta, 4) + ",";
  json += "\"leftTicks\":" + String(getLeftTicks()) + ",";
  json += "\"rightTicks\":" + String(getRightTicks());
  json += "}";
  server.send(200, "application/json", json);
}

static void handleGoto() {
  if (server.hasArg("x") && server.hasArg("y")) {
    setTarget(server.arg("x").toFloat(), server.arg("y").toFloat());
    server.send(200, "text/plain", "Navigating");
  } else {
    server.send(400, "text/plain", "Missing x/y");
  }
}
static void handleNavCancel() { cancelNavigation(); server.send(200, "text/plain", "Cancelled"); }
static void handleNavStatus() {
  Pose p = getPose();
  float dx = getTargetX() - p.x;
  float dy = getTargetY() - p.y;
  float dist = sqrtf(dx*dx + dy*dy);
  String json = "{\"navigating\":" + String(isNavigating() ? "true" : "false") +
                ",\"reached\":" + String(isTargetReached() ? "true" : "false") +
                ",\"blocked\":" + String(isBlocked() ? "true" : "false") +
                ",\"targetX\":" + String(getTargetX(), 1) +
                ",\"targetY\":" + String(getTargetY(), 1) +
                ",\"distance\":" + String(dist, 1) + "}";
  server.send(200, "application/json", json);
}

static void handleControl() {
  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
  html += "<style>body{margin:0;background:#111;color:#eee;font-family:sans-serif;text-align:center}";
  html += "video{width:100%;max-height:45vh;background:#000}";
  html += "button{padding:12px 18px;margin:6px;border:none;border-radius:8px;background:#008CBA;color:#fff;font-size:16px}";
  html += ".stop{background:#d90429}</style></head><body>";
  html += "<h2>Rover Control</h2>";
  html += "<video id=\"cam\" autoplay playsinline muted></video>";
  html += "<p><button onclick=\"fetch('/forward')\">FWD</button></p>";
  html += "<p><button onclick=\"fetch('/left')\">LEFT</button><button class=\"stop\" onclick=\"fetch('/stop')\">STOP</button><button onclick=\"fetch('/right')\">RIGHT</button></p>";
  html += "<p><button onclick=\"fetch('/backward')\">BACK</button></p>";
  html += "<p><button onclick=\"startCam()\">Start Camera</button></p>";
  html += "<script>";
  html += "async function startCam(){try{const s=await navigator.mediaDevices.getUserMedia({video:{facingMode:'environment'}});document.getElementById('cam').srcObject=s;}catch(e){alert(e);}}";
  html += "</script></body></html>";
  server.send(200, "text/html", html);
}

static void handleDashboard() {
  String html = "<!DOCTYPE html><html><head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">";
  html += "<style>body{margin:0;background:#0b0f14;color:#e6edf3;font-family:sans-serif}";
  html += "header{padding:10px;font-size:18px;border-bottom:1px solid #222}";
  html += "#cam{width:100%;max-height:35vh;background:#000}";
  html += ".row{display:flex;gap:8px;justify-content:center;margin:8px}";
  html += "button{padding:10px 14px;border:1px solid #333;border-radius:8px;background:#151b23;color:#e6edf3}";
  html += "#telem{font-family:monospace;font-size:12px;padding:8px;white-space:pre}";
  html += "canvas{display:block;margin:8px auto;background:#0f141b;border:1px solid #222}</style></head><body>";
  html += "<header>Autonomous Dustbin Rover - Dashboard</header>";
  html += "<video id=\"cam\" autoplay playsinline muted></video>";
  html += "<div class=\"row\"><button onclick=\"startCam()\">Camera</button><button onclick=\"send('/forward')\">FWD</button><button onclick=\"send('/stop')\">STOP</button></div>";
  html += "<div class=\"row\"><button onclick=\"send('/left')\">LEFT</button><button onclick=\"send('/right')\">RIGHT</button><button onclick=\"send('/backward')\">BACK</button></div>";
  html += "<div id=\"telem\">waiting...</div>";
  html += "<canvas id=\"map\" width=\"320\" height=\"320\"></canvas>";
  html += "<script>";
  html += "function send(p){fetch(p);}";
  html += "async function startCam(){try{const s=await navigator.mediaDevices.getUserMedia({video:{facingMode:'environment'}});document.getElementById('cam').srcObject=s;}catch(e){alert(e);}}";
  html += "const ws=new WebSocket('ws://'+location.hostname+':81/');";
  html += "const ctx=document.getElementById('map').getContext('2d');";
  html += "const cells=new Set();";
  html += "ws.onmessage=e=>{const d=JSON.parse(e.data);document.getElementById('telem').textContent=JSON.stringify(d,null,2);";
  html += "const x=Math.round(d.pose.x/50)+160, y=Math.round(d.pose.y/50)+160;";
  html += "cells.add(x+','+y);ctx.fillStyle='#2a9d8f';cells.forEach(c=>{const[a,b]=c.split(',');ctx.fillRect(+a,+b,2,2);});";
  html += "ctx.fillStyle='#e76f51';ctx.fillRect(x-2,y-2,4,4);};";
  html += "</script></body></html>";
  server.send(200, "text/html", html);
}

static void handleMappingStart() { startMapping(); server.send(200, "text/plain", "Mapping started"); }
static void handleMappingStop() { stopMapping(); server.send(200, "text/plain", "Mapping stopped"); }
static void handleMap() { server.send(200, "application/json", getMapJson()); }

static void handleReturnHome() { setTarget(0, 0); server.send(200, "text/plain", "Returning home"); }

static void handleWaypoint() {
  if (server.hasArg("x") && server.hasArg("y")) {
    addWaypoint(server.arg("x").toFloat(), server.arg("y").toFloat());
    server.send(200, "text/plain", "Waypoint added");
  } else {
    server.send(400, "text/plain", "Missing x/y");
  }
}
static void handleWaypointsClear() { clearWaypoints(); server.send(200, "text/plain", "Cleared"); }

static void handlePhoneData() {
  String body = server.arg("plain");
  if (body.length() == 0) body = server.arg(0);
  lastPhoneData = body;
  Serial.println("Phone data: " + body);
  server.send(200, "text/plain", "OK");
}
static void handlePhoneStatus() {
  server.send(200, "application/json", lastPhoneData);
}

static void handleCmdVel() {
  if (server.hasArg("l") && server.hasArg("r")) {
    setLeftSide(server.arg("l").toInt());
    setRightSide(server.arg("r").toInt());
    lastCmdTime = millis();
    cmdVelActive = true;
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Missing l/r");
  }
}

static void handleSetTime() {
  if (server.hasArg("epoch")) {
    time_t t = server.arg("epoch").toInt();
    struct timeval tv { t, 0 };
    settimeofday(&tv, nullptr);
    server.send(200, "text/plain", "Time set");
  } else {
    server.send(400, "text/plain", "Missing epoch");
  }
}
static void handleTime() {
  time_t now = time(nullptr);
  server.send(200, "text/plain", String((long)now));
}

static void handleMissionSave() { saveMission(); server.send(200, "text/plain", "Mission saved"); }
static void handleMissionLoad() { loadMission(); server.send(200, "text/plain", "Mission loaded"); }


static void handleObstacles() { server.send(200, "application/json", getObstaclesJson()); }
static void handleObstacleAdd() {
  if (server.hasArg("x") && server.hasArg("y")) {
    float w = server.hasArg("w") ? server.arg("w").toFloat() : 200.0f;
    float h = server.hasArg("h") ? server.arg("h").toFloat() : 200.0f;
    float d = server.hasArg("d") ? server.arg("d").toFloat() : 200.0f;
    addObstacle(server.arg("x").toFloat(), server.arg("y").toFloat(), w, h, d);
    server.send(200, "text/plain", "Obstacle added");
  } else {
    server.send(400, "text/plain", "Missing x/y");
  }
}
static void handleObstaclesClear() { clearObstacles(); server.send(200, "text/plain", "Obstacles cleared"); }
static void handleObstaclesSet() {
  String body = server.arg("plain");
  if (body.length() == 0) body = server.arg(0);
  if (loadObstaclesJson(body)) server.send(200, "text/plain", "Obstacles set");
  else server.send(400, "text/plain", "Invalid JSON");
}

static void handlePlan() {
  if (!server.hasArg("x") || !server.hasArg("y")) { server.send(400,"text/plain","Missing x/y"); return; }
  server.send(200, "application/json", planPathJson(server.arg("x").toFloat(), server.arg("y").toFloat()));
}
static void handleNavigate() {
  if (!server.hasArg("x") || !server.hasArg("y")) { server.send(400,"text/plain","Missing x/y"); return; }
  bool ok = planAndNavigate(server.arg("x").toFloat(), server.arg("y").toFloat());
  server.send(ok?200:404, "text/plain", ok ? "Navigating planned path" : "No path found");
}
static void handleNavBlocked() {
  server.send(200, "application/json", String("{\"blocked\":") + (isBlocked() ? "true" : "false") + "}");
}


static void handleMapUpload() {
  String body = server.arg("plain");
  if (body.length() == 0) body = server.arg(0);
  // validate JSON
  JsonDocument doc;
  if (deserializeJson(doc, body) != DeserializationError::Ok) {
    server.send(400, "text/plain", "Invalid JSON");
    return;
  }
  File f = LittleFS.open("/map.json", "w");
  if (f) { f.print(body); f.close(); }
  loadMapJson(body);
  server.send(200, "text/plain", "Map uploaded");
}

static void handleSetDock() {
  if (server.hasArg("x") && server.hasArg("y")) {
    dockX = server.arg("x").toFloat();
    dockY = server.arg("y").toFloat();
    preferences.putFloat("dockX", dockX);
    preferences.putFloat("dockY", dockY);
    server.send(200, "text/plain", "Dock set");
  } else {
    server.send(400, "text/plain", "Missing x/y");
  }
}
static void handleDock() {
  float x = preferences.getFloat("dockX", 0);
  float y = preferences.getFloat("dockY", 0);
  setTarget(x, y);
  server.send(200, "text/plain", "Navigating to dock");
}
static void handleCalibrateImu() { calibrateImuBias(); server.send(200, "text/plain", "IMU calibrated"); }
static void handleResetPose() { resetPose(); server.send(200, "text/plain", "Pose reset"); }

static void handleBattery() {
  if (Config::BatteryPin < 0) { server.send(200, "application/json", "{\"enabled\":false}"); return; }
  int raw = analogRead(Config::BatteryPin);
  float volts = raw * (3.3f / 4095.0f) * 2.0f; // adjust divider
  String json = "{\"enabled\":true,\"raw\":" + String(raw) + ",\"volts\":" + String(volts, 2) + "}";
  server.send(200, "application/json", json);
}

static void handleDockStatus() {
  float x = preferences.getFloat("dockX", 0);
  float y = preferences.getFloat("dockY", 0);
  String json = "{\"dockX\":" + String(x,1) + ",\"dockY\":" + String(y,1) + ",\"navigating\":" + String(isNavigating()?"true":"false") + "}";
  server.send(200, "application/json", json);
}

static void handleConfig() {
  if (server.hasArg("wheelDiameter")) preferences.putFloat("wheelDiameter", server.arg("wheelDiameter").toFloat());
  if (server.hasArg("wheelBase")) preferences.putFloat("wheelBase", server.arg("wheelBase").toFloat());
  if (server.hasArg("ticksPerRev")) preferences.putFloat("ticksPerRev", server.arg("ticksPerRev").toFloat());
  server.send(200, "text/plain", "Config updated");
}
static void handleConfigGet() {
  String json = "{";
  json += "\"wheelDiameter\":" + String(preferences.getFloat("wheelDiameter", 65.0), 2) + ",";
  json += "\"wheelBase\":" + String(preferences.getFloat("wheelBase", 150.0), 2) + ",";
  json += "\"ticksPerRev\":" + String(preferences.getFloat("ticksPerRev", 20.0), 2);
  json += "}";
  server.send(200, "application/json", json);
}

void initWebServer() {
  preferences.begin("rover", false);
  roverMode = modeFromString(preferences.getString("roverMode", "manual"));
  obstacleAvoidanceEnabled = preferences.getBool("avoidance", true);

  server.on("/", handleRoot);
  server.on("/sensors", handleSensors);
  server.on("/set-mode", handleSetMode);
  server.on("/manual-drive", handleManualDrive);
  server.on("/toggle-avoidance", handleToggleAvoidance);
  server.on("/lid-open", handleLidOpen);
  server.on("/lid-close", handleLidClose);
  server.on("/forward", handleForward);
  server.on("/backward", handleBackward);
  server.on("/left", handleLeft);
  server.on("/right", handleRight);
  server.on("/stop", handleStop);
  server.on("/pose", handlePose);
  server.on("/calibrate-imu", handleCalibrateImu);
  server.on("/reset-pose", handleResetPose);
  server.on("/control", handleControl);
  server.on("/dashboard", handleDashboard);
  server.on("/goto", handleGoto);
  server.on("/nav-cancel", handleNavCancel);
  server.on("/nav-status", handleNavStatus);
  server.on("/nav-blocked", handleNavBlocked);
  server.on("/return-home", handleReturnHome);
  server.on("/set-dock", handleSetDock);
  server.on("/dock", handleDock);
  server.on("/dock-status", handleDockStatus);
  server.on("/waypoint", handleWaypoint);
  server.on("/waypoints-clear", handleWaypointsClear);
  server.on("/mission-save", handleMissionSave);
  server.on("/mission-load", handleMissionLoad);
  server.on("/mapping-start", handleMappingStart);
  server.on("/mapping-stop", handleMappingStop);
  server.on("/map", handleMap);
  server.on("/map-upload", HTTP_POST, handleMapUpload);
  server.on("/obstacles", HTTP_GET, handleObstacles);
  server.on("/obstacles", HTTP_POST, handleObstaclesSet);
  server.on("/obstacle", handleObstacleAdd);
  server.on("/obstacles-clear", handleObstaclesClear);
  server.on("/plan", handlePlan);
  server.on("/navigate", handleNavigate);
  server.on("/phone-data", HTTP_POST, handlePhoneData);
  server.on("/phone-status", handlePhoneStatus);
  server.on("/set-time", handleSetTime);
  server.on("/time", handleTime);
  server.on("/config", HTTP_GET, handleConfigGet);
  server.on("/config", HTTP_POST, handleConfig);
  server.on("/battery", handleBattery);
  server.on("/cmd-vel", handleCmdVel);

  dockX = preferences.getFloat("dockX", 0);
  dockY = preferences.getFloat("dockY", 0);
  server.begin();
  webSocket.begin();
  webSocket.onEvent([](uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
    if (type == WStype_TEXT) {
      String msg = String((char*)payload).substring(0, length);
      // simple commands
      if (msg == "forward") { setLeftSide(Config::FixedAutoSpeed); setRightSide(Config::FixedAutoSpeed); }
      else if (msg == "backward") { setLeftSide(-Config::FixedAutoSpeed); setRightSide(-Config::FixedAutoSpeed); }
      else if (msg == "left") { setLeftSide(-Config::FixedAutoSpeed); setRightSide(Config::FixedAutoSpeed); }
      else if (msg == "right") { setLeftSide(Config::FixedAutoSpeed); setRightSide(-Config::FixedAutoSpeed); }
      else if (msg == "stop") { stopAllMotors(); }
      else if (msg.startsWith("goto:")) {
        // format goto:x,y
        int comma = msg.indexOf(',', 5);
        if (comma > 0) setTarget(msg.substring(5, comma).toFloat(), msg.substring(comma+1).toFloat());
      }
    }
  });
  Serial.println("Web server started");
  Serial.println("WebSocket started on port 81");
}

unsigned long getLastCmdTime() { return lastCmdTime; }

void handleWebClient() {
  server.handleClient();
  webSocket.loop();

  unsigned long now = millis();
  if (cmdVelActive && (now - lastCmdTime > 1000) && !isNavigating()) {
    stopAllMotors();
    cmdVelActive = false;
  }
  if (now - lastWsBroadcast > 500) {
    lastWsBroadcast = now;
    float dist = readDistanceCm();
    int irL = readIrLeft();
    int irR = readIrRight();
    Pose p = getPose();
    String json = "{";
    json += "\"dist\":" + (dist < 0 ? "\"Out of range\"" : String(dist, 1)) + ",";
    json += "\"irLeft\":" + String(irL) + ",";
    json += "\"irRight\":" + String(irR) + ",";
    json += "\"mode\":\"" + String(modeToString(roverMode)) + "\",";
    json += "\"avoidance\":" + String(obstacleAvoidanceEnabled ? "true" : "false") + ",";
    json += "\"pose\":{\"x\":" + String(p.x,2) + ",\"y\":" + String(p.y,2) + ",\"theta\":" + String(p.theta,4) + "},";
    Pose _p = getPose();
    float _dx = getTargetX() - _p.x;
    float _dy = getTargetY() - _p.y;
    float _dist = sqrtf(_dx*_dx + _dy*_dy);
    json += "\"nav\":{\"navigating\":" + String(isNavigating() ? "true" : "false") +
            ",\"reached\":" + String(isTargetReached() ? "true" : "false") +
            ",\"blocked\":" + String(isBlocked() ? "true" : "false") +
            ",\"targetX\":" + String(getTargetX(), 1) +
            ",\"targetY\":" + String(getTargetY(), 1) +
            ",\"distance\":" + String(_dist, 1) + "}";
    json += "}";
    webSocket.broadcastTXT(json);
  }
}
