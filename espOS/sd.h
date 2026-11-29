#pragma once

void sdReader() {
  oled.clear();
  oled.setScale(2);
  oled.setCursor(10,5);
  oled.print("сд карточка работает");
  oled.update();
}