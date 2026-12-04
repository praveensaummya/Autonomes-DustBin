#include <WiFi.h>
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
#include <ArduinoOTA.h>
#include "mapping.h"
#include "obstacles.h"
#include "web_server.h"

void setup() {
  Serial.begin(115200);
  delay(1000);

  initLcd();
  initImu();
  initEncoders();
  initOdometry();
  initNavigation();
  initMapping();
  initObstacles();
  initMotors();
  initSensors();
  initLid();

  initWebServer();

  WiFi.begin(Config::Ssid, Config::Password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    isHomeConnected = true;
    Serial.print("Connected! IP address: ");
    Serial.println(WiFi.localIP());
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    ArduinoOTA.setHostname("dustbin-rover");
    ArduinoOTA.begin();
    updateLcd(WiFi.localIP().toString(), isHomeConnected, roverMode);
  } else {
    isHomeConnected = false;
    WiFi.disconnect(true);
    WiFi.softAP(Config::ApSsid, Config::ApPassword);
    Serial.print("AP IP address: ");
    Serial.println(WiFi.softAPIP());
    updateLcd(WiFi.softAPIP().toString(), isHomeConnected, roverMode);
  }
}

void loop() {
  handleWebClient();
  ArduinoOTA.handle();
  updateOdometry();
  updateNavigation();
  // Auto-dock after 5 min idle (no cmd-vel)
  static unsigned long lastActivity = millis();
  if (millis() - getLastCmdTime() < 1000) lastActivity = millis();
  if (!isNavigating() && millis() - lastActivity > 300000) {
    navigateToDock();
    lastActivity = millis();
  }
  updateMapping();

  unsigned long currentMillis = millis();
  if (currentMillis - lastSensorCheck > Config::SensorIntervalMs) {
    lastSensorCheck = currentMillis;
    float dist = readDistanceCm();
    int irL = readIrLeft();
    int irR = readIrRight();

    bool obstacleNear = obstacleAvoidanceEnabled && ((dist > 0 && dist < Config::ObstacleDistanceCm) || irL == 0 || irR == 0);
    bool obstacleClose = obstacleAvoidanceEnabled && ((dist > 0 && dist < Config::AutoStopDistanceCm) || irL == 0 || irR == 0);

    if (roverMode == RoverMode::Auto) {
      if (obstacleClose) {
        stopAllMotors();
      } else {
        setLeftSide(Config::FixedAutoSpeed);
        setRightSide(Config::FixedAutoSpeed);
      }
    } else if (obstacleNear && (getLastLeftSpeed() > 0 || getLastRightSpeed() > 0)) {
      stopAllMotors();
    }
  }
}
