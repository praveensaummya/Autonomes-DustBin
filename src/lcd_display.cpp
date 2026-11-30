#include "lcd_display.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

static LiquidCrystal_I2C lcd(Config::LcdAddress, Config::LcdCols, Config::LcdRows);

static byte wifiIcon[8] = {B00000, B01110, B10001, B00100, B01010, B00000, B00100, B00000};
static byte apIcon[8] = {B11111, B10001, B10101, B10001, B11111, B00100, B01110, B11111};
static byte manualIcon[8] = {B00000, B01110, B11111, B01110, B00100, B01110, B10001, B00000};
static byte autoIcon[8] = {B01010, B11111, B10101, B01110, B01110, B10101, B11111, B01010};

static String padLine(const String& text, int width) {
  String line = text;
  while ((int)line.length() < width) line += " ";
  return line;
}

void initLcd() {
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, wifiIcon);
  lcd.createChar(1, apIcon);
  lcd.createChar(2, manualIcon);
  lcd.createChar(3, autoIcon);
}

void updateLcd(const String& ipStr, bool homeConnected, RoverMode mode) {
  lcd.setCursor(0, 0);
  lcd.write(homeConnected ? byte(0) : byte(1));
  lcd.print(" ");
  lcd.print(padLine(ipStr, 14));

  lcd.setCursor(0, 1);
  lcd.write(mode == RoverMode::Manual ? byte(2) : byte(3));
  lcd.print(" ");
  String modeLabel = mode == RoverMode::Manual ? "MANUAL" : "AUTO";
  lcd.print(padLine(modeLabel, 14));
}
