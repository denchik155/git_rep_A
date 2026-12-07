#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <GyverOLED.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>

GyverOLED<SSD1306_128x64, OLED_BUFFER> oled;
#define I2C_SDA 13
#define I2C_SCL 7

#include "buttons.h"
#include "ui.h"
#include "storage.h"
#include "net_text.h"
#include "textview.h"
#include "SDRead.h"
#include "games.h"
#include "usb200.h"
#include "drower.h"

struct App { const char* name; void (*run)(); };
static const App APPS[] = {
  {"1.ФАЙЛЫ",   sdReader},
  {"2.ИГРЫ",   games},
  {"3.USB200",  usb200},
  {"4.РИСОВАЛКА",    drower},
  {"5.ТЕКСТ",    textView},
};
static const int APP_COUNT = sizeof(APPS) / sizeof(APPS[0]);
static const int MENU_VIS  = 5;

static int  currentApp = 0;
static int  menuTop    = 0;
static bool menuDirty  = true;

void drawMenu() {
  oled.clear();


  if (currentApp < menuTop) menuTop = currentApp;
  if (currentApp >= menuTop + MENU_VIS) menuTop = currentApp - MENU_VIS + 1;

  for (int i = 0; i < MENU_VIS; i++) {
    int idx = menuTop + i;
    if (idx >= APP_COUNT) break;
    oled.setCursor(2, i + 1);
    oled.print(idx == currentApp ? '>' : ' ');
    oled.print(APPS[idx].name);
    if (idx == 4 && netText.length()) {
      oled.setCursor(96, i + 1);
      oled.print(netText.length());
    }
  }
  oled.update();
}
<<<<<<< HEAD

void setup() {
  Serial.begin(115200);
  btn.begin();

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);
  oled.init();
  oled.clear();
 
  
  

  storageBegin();
  randomSeed((uint32_t)esp_random());
  netBegin();

  menuDirty = true;
=======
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
>>>>>>> 11e86b0d304d47476fbc038944933115f6fe32e1
}

void loop() {
  btn.update();
  netTask();

  if (btn.repeat(B_UP))   { currentApp = (currentApp - 1 + APP_COUNT) % APP_COUNT; menuDirty = true; }
  if (btn.repeat(B_DOWN)) { currentApp = (currentApp + 1) % APP_COUNT;             menuDirty = true; }

  if (btn.pressed(B_RIGHT)) {
    btnWaitRelease();
    APPS[currentApp].run();         
    btnWaitRelease();
    menuDirty = true;
  }

  if (menuDirty) { drawMenu(); menuDirty = false; }
  delay(5);
}