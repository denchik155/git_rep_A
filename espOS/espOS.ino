#include <GyverOLED.h>
#include <Wire.h>

GyverOLED<SSD1306_128x64, OLED_BUFFER> oled;


#define BTN_LEFT  1
#define BTN_UP    2
#define BTN_RIGHT 3
#define BTN_DOWN  4

#include "sd.h"
#include "games.h"
#include "usb200.h"
#include "drower.h"

int posX = 1;
int posY = 1;

typedef void (*AppFunction)();
AppFunction apps[] = {sdReader, games, usb200, drower};
const char* appNames[] = {"1.файлы", "2.игры", "3.usb200", "4.рисовалка"};
const int APP_COUNT = sizeof(apps) / sizeof(apps[0]);

int currentApp = 0;
bool inMenu = true;

void setup() {
  pinMode(BTN_LEFT,  INPUT_PULLUP);
  pinMode(BTN_UP,    INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_DOWN,  INPUT_PULLUP);

  Wire.begin(13, 7);
  oled.init();
  oled.clear();
  oled.update();
}

void drawMenu() {
  oled.clear();
  oled.setScale(1);
  oled.setCursor(0, 0);
  oled.print("=====================");
  for (int i = 0; i < APP_COUNT; i++) {
    oled.setCursor(10, (i + 1) * 1);
    oled.print(i == currentApp ? ">" : " ");
    oled.print(appNames[i]);
  }
  oled.update();
}
void loop() {
  if (inMenu) {
    if (!digitalRead(BTN_UP)) {
      currentApp = (currentApp - 1 + APP_COUNT) % APP_COUNT;
      delay(25);
    }
    if (!digitalRead(BTN_DOWN)) {
      currentApp = (currentApp + 1) % APP_COUNT;
      delay(150);
    }
    if (!digitalRead(BTN_RIGHT)) {
      inMenu = false;
      apps[currentApp]();
      delay(150);
    }
    drawMenu();
  } else {
    if (currentApp != 3) {
      if (!digitalRead(BTN_LEFT)) {
        inMenu = true;
        delay(150);
      }
    else {
      if (digitalRead(BTN_LEFT) == LOW) {
        unsigned long holdStart = millis();

        while (digitalRead(BTN_LEFT) == LOW) {
          if (millis() - holdStart >= 2000) {
            inMenu = true
            while (digitalRead(BTN_LEFT) == LOW) {
              delay(10);
            }
            break;
          }
          delay(10);
        }
      }
    }
  }
}
