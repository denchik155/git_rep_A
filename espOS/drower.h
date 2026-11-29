#include "esp32-hal-gpio.h"
#pragma once

extern int posX;
extern int posY;

void drower(){
  oled.clear();
  oled.rect(0, 0, 127, 63, OLED_STROKE);
  oled.setCursor(1,1);
  /*if (digitalRead(BTN_UP) == HIGH && digitalRead(BTN_DOWN) == HIGH && digitalRead(BTN_RIGHT) == HIGH && digitalRead(BTN_LEFT) == HIGH){
    oled.dot(posX,posY,1);
    oled.update();
    delay(300);
    oled.dot(posX,posY,0);}*/
  if (digitalRead(BTN_UP) == LOW && posY <= 1) {
    posY += 1;
    oled.dot(posX,posY,1);
  } else if (digitalRead(BTN_DOWN) == LOW && posY >= 63) {
    posY -= 1;
    oled.dot(posX,posY,1);
  } else if (digitalRead(BTN_LEFT) == LOW && posX <= 1){
    posX += 1;
    oled.dot(posX,posY,1);
  } else if (digitalRead(BTN_RIGHT) == LOW && posX >= 127) {
    posX -= 1;
    oled.dot(posX,posY,0);
  }
  oled.update();
}