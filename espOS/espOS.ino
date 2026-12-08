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
#include "sprites_for_menu.h"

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

//попиксельная отрисовка
void drawPixelArt(int x, int y, const char* const sprite[], int height) {
  for (int row = 0; row < height; row++) {
    const char* str = sprite[row];
    int len = strlen(str);
    for (int col = 0; col < len; col++) {
      if (str[col] == '#') {
        oled.dot(x + col, y + row);
      }
    }
  }
}

void drawMenu() {
  oled.clear();
  oled.rect(0, 0, 127, 63, OLED_STROKE);
  oled.line(79, 1, 79, 63, OLED_STROKE);
  drawPixelArt(79, 1, IK_FILE, ART_H(IK_FILE));

  if (currentApp < menuTop) menuTop = currentApp;
  if (currentApp >= menuTop + MENU_VIS) menuTop = currentApp - MENU_VIS + 1;

  for (int i = 0; i < MENU_VIS; i++) {
    int idx = menuTop + i;
    if (idx >= APP_COUNT) break;

 
    if (idx == currentApp) {
       drawPixelArt(2, (i + 1) * 8, CURSOR, ART_H(CURSOR)); 
    }
    oled.setCursor(12, i + 1); 
    oled.print(APPS[idx].name);

    if (idx == 4 && netText.length()) {
      oled.setCursor(50, i + 1);
      oled.print("[");
      oled.print(netText.length());
      oled.print("]");
    }
  }
  oled.update();
}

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