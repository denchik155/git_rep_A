#include "esp32-hal-gpio.h"
#pragma once

void drower(){
  extern int posX;
  extern int posY;
  oled.clear();
  oled.rect(0, 0, 127, 63, OLED_STROKE);
  oled.update();
  posX = 1;
  posY = 1;
  while (digitalRead(BTN_RIGHT) == LOW){
    delay(10);
  }
  while (true) {
    if (digitalRead(BTN_LEFT) == LOW){
      while(digitalRead(BTN_LEFT) == LOW) delay(10);
      break;
    }
    bool moved = false;
    if (digitalRead(BTN_UP) == LOW && posY > 1) { posY--; moved = true; }
    if (digitalRead(BTN_DOWN) == LOW && posY < 62) { posY++; moved = true; }
    if (digitalRead(BTN_RIGHT) == LOW && posX < 126) { posX++; moved = true; }

    if (moved) {
      oled.dot(posX,posY,1);
      oled.update();
      delay(10);
    }
    delay(1);
  }
}