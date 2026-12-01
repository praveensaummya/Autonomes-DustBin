#include "web_server.h"
#include "config.h"
#include "state.h"
#include "motors.h"
#include "sensors.h"
#include "lid.h"
#include "lcd_display.h"
#include "imu.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

static WebServer server(80);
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

  server.begin();
  Serial.println("Web server started");
}

void handleWebClient() {
  server.handleClient();
}
